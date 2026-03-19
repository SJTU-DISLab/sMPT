#ifndef SMPT_TREE_H
#define SMPT_TREE_H

#include "types.h"
#include "do_object.h"
#include <vector>
#include <map>
#include <string>
#include <ctime>

namespace merkle {

// 区域信息结构
struct RegionInfo {
    uint8_t cityCode;       // 城市哈希码 (0x00-0x0F)
    uint8_t districtCode;   // 行政区哈希码 (0x00-0x0F)
    std::string cityName;
    std::string districtName;
    int32_t minLat, maxLat; // 纬度范围 (1e-7度)
    int32_t minLng, maxLng; // 经度范围 (1e-7度)
};

// 网关区域信息
struct GatewayInfo {
    std::string gatewayId;     // 网关 UUID
    uint8_t cityCode;          // 所属城市
    uint8_t districtCode;      // 所属行政区
    uint64_t areaHash;         // 网关UUID后48bits (12 nibbles)
};

// 数据格式映射
struct DataFormatInfo {
    std::string formatName;
    uint8_t formatCode;        // 1 nibble (0x0-0xF)
};

// sMPT 节点结构
struct sMPTNode {
    enum NodeType { LEAF, EXTENSION, BRANCH };
    NodeType type;
    std::vector<uint8_t> path;  // nibble 路径
    Bytes value;                 // 叶节点的值 (RLP 编码的 DOObject)
    sMPTNode* children[16] = {nullptr};  // 分支节点的子节点
    
    sMPTNode() : type(LEAF) {}
};

// sMPT 树 - 单层时空 Merkle Patricia Trie
// 36-nibble 复合键格式:
// [2 城市哈希][2 行政区哈希][12 网关区域哈希][10 时间戳][1 数据格式][9 DO索引]
class sMPTTree {
public:
    sMPTTree();
    ~sMPTTree();
    
    // 初始化哈希映射表
    void initHashMaps();
    
    // 注册城市
    void registerCity(const std::string& cityName, uint8_t code, 
                      int32_t minLat, int32_t maxLat, int32_t minLng, int32_t maxLng);
    
    // 注册行政区
    void registerDistrict(const std::string& cityName, const std::string& districtName, uint8_t code,
                          int32_t minLat, int32_t maxLat, int32_t minLng, int32_t maxLng);
    
    // 注册网关
    void registerGateway(const std::string& gatewayId, const std::string& cityName, 
                         const std::string& districtName);
    
    // 注册数据格式
    void registerDataFormat(const std::string& formatName, uint8_t code);
    
    // 插入 DO 对象
    void insert(const DOObject& obj);
    
    // 精确查找
    bool find(const DOObject& obj, Bytes& outValue) const;
    
    // 区域范围查询
    std::vector<DOObject> rangeQuery(time_t startTimeMin, time_t startTimeMax,
                                      time_t endTimeMin, time_t endTimeMax,
                                      int32_t minLat, int32_t maxLat,
                                      int32_t minLng, int32_t maxLng) const;
    
    // 按城市查询
    std::vector<DOObject> queryByCity(uint8_t cityCode) const;
    
    // 按行政区查询
    std::vector<DOObject> queryByDistrict(uint8_t cityCode, uint8_t districtCode) const;
    
    // 获取根哈希
    Hash256 getRootHash() const;
    
    // 获取节点数量
    size_t getNodeCount() const;
    
    // 获取总大小
    size_t getTotalSize() const;
    
    // 调试方法：生成复合键并返回
    std::vector<uint8_t> generateCompositeKeyDebug(const DOObject& obj) const {
        return generateCompositeKey(obj);
    }
    
    // 调试方法：获取根节点类型
    int getRootNodeType() const {
        if (!root) return -1;
        return static_cast<int>(root->type);
    }
    
    // 调试方法：获取根节点路径
    std::vector<uint8_t> getRootNodePath() const {
        if (!root || root->path.empty()) return {};
        return root->path;
    }
    
    // 调试方法：获取根节点子节点类型
    std::vector<int> getRootChildTypes() const {
        std::vector<int> types;
        if (!root) return types;
        if (root->type == sMPTNode::EXTENSION && root->children[0]) {
            types.push_back(static_cast<int>(root->children[0]->type));
            // 如果子节点是 BRANCH，获取有效分支
            if (root->children[0]->type == sMPTNode::BRANCH) {
                for (int i = 0; i < 16; i++) {
                    if (root->children[0]->children[i]) {
                        types.push_back(i + 100);  // 添加 100 表示这是分支索引
                    }
                }
            }
        } else if (root->type == sMPTNode::BRANCH) {
            for (int i = 0; i < 16; i++) {
                if (root->children[i]) {
                    types.push_back(i + 100);
                }
            }
        }
        return types;
    }
    
    // 调试方法：收集所有条目
    size_t countAllEntries() const {
        std::vector<std::pair<std::vector<uint8_t>, Bytes>> entries;
        collectAllEntries(root, {}, entries);
        return entries.size();
    }
    
    // 清空树
    void clear();
    
    // 打印树信息
    void printTree() const;
    
    // 打印哈希映射表
    void printHashMaps() const;

private:
    sMPTNode* root;
    size_t nodeCount;
    size_t totalSize;
    
    // 哈希映射表
    std::map<std::string, RegionInfo> cityMap;              // 城市名 -> 城市信息
    std::map<std::string, RegionInfo> districtMap;          // "城市_行政区" -> 行政区信息
    std::map<std::string, GatewayInfo> gatewayMap;          // 网关ID -> 网关信息
    std::map<std::string, DataFormatInfo> dataFormatMap;    // 格式名 -> 格式信息
    
    // 根据坐标查找城市
    uint8_t findCityByCoord(int32_t lat, int32_t lng) const;
    
    // 根据坐标查找行政区
    uint8_t findDistrictByCoord(uint8_t cityCode, int32_t lat, int32_t lng) const;
    
    // 获取网关的区域哈希 (后48bits)
    uint64_t getGatewayAreaHash(const std::string& gatewayId) const;
    
    // 获取数据格式代码
    uint8_t getDataFormatCode(const std::string& format) const;
    
    // 计算 DOID 的 keccak 哈希前 36 bits (9 nibbles)
    uint64_t getDOIDIndex(const std::string& doid) const;
    
    // 生成 36-nibble 复合键
    std::vector<uint8_t> generateCompositeKey(const DOObject& obj) const;
    
    // 递归插入
    void insert(sMPTNode*& node, const std::vector<uint8_t>& key, 
                size_t depth, const Bytes& value);
    
    // 递归查找
    bool find(sMPTNode* node, const std::vector<uint8_t>& key, 
              size_t depth, Bytes& outValue) const;
    
    // 递归删除
    void deleteNode(sMPTNode* node);
    
    // 计算节点哈希
    Hash256 computeNodeHash(sMPTNode* node) const;
    
    // 查找共同前缀长度
    static size_t commonPrefixLength(const std::vector<uint8_t>& a, 
                                      const std::vector<uint8_t>& b,
                                      size_t startA = 0, size_t startB = 0);
    
    // 收集所有条目（用于范围查询）
    void collectAllEntries(sMPTNode* node, std::vector<uint8_t> prefix,
                           std::vector<std::pair<std::vector<uint8_t>, Bytes>>& entries) const;
    
    // 收集指定前缀的条目
    void collectEntriesWithPrefix(sMPTNode* node, const std::vector<uint8_t>& targetPrefix,
                                  std::vector<uint8_t> currentPrefix,
                                  std::vector<std::pair<std::vector<uint8_t>, Bytes>>& entries) const;
};

} // namespace merkle

#endif // SMPT_TREE_H
