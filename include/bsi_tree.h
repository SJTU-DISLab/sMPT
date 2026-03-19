#ifndef BSI_TREE_H
#define BSI_TREE_H

#include "types.h"
#include "do_object.h"
#include <vector>
#include <ctime>
#include <utility>

namespace merkle {

// BSI 节点结构 - 二叉空间索引树
struct BSINode {
    BSINode* children[2] = {nullptr, nullptr};  // 0: 左/下, 1: 右/上
    Bytes value;           // 叶节点存储的 RLP 编码数据
    DOObject doObject;     // 存储原始对象（用于范围查询）
    
    BSINode() {}
};

// BSI 树 - 2D 二进制空间索引哈希树
// 使用 Z-order 曲线进行空间索引
class BSITree {
public:
    BSITree();
    ~BSITree();
    
    // 插入 DO 对象
    void insert(const DOObject& obj);
    
    // 精确查找
    bool find(const DOObject& obj, Bytes& outValue) const;
    
    // 空间范围查询
    std::vector<DOObject> rangeQuery(int32_t minLat, int32_t maxLat,
                                      int32_t minLng, int32_t maxLng) const;
    
    // 时间范围查询
    std::vector<DOObject> timeRangeQuery(time_t startMin, time_t startMax,
                                          time_t endMin, time_t endMax) const;
    
    // 时空组合查询
    std::vector<DOObject> spatioTemporalQuery(int32_t minLat, int32_t maxLat,
                                               int32_t minLng, int32_t maxLng,
                                               time_t startMin, time_t startMax,
                                               time_t endMin, time_t endMax) const;
    
    // 获取根哈希
    Hash256 getRootHash() const;
    
    // 获取节点数量
    size_t getNodeCount() const;
    
    // 获取总大小
    size_t getTotalSize() const;
    
    // 清空树
    void clear();
    
    // 打印树信息
    void printTree() const;

private:
    static const size_t MAX_DEPTH = 64;  // 最大深度 (32 lat bits + 32 lng bits)
    
    BSINode* root;
    size_t nodeCount;
    size_t totalSize;
    
    // 获取 DO 对象的中心坐标
    std::pair<int32_t, int32_t> getCenter(const DOObject& obj) const;
    
    // 生成空间路径
    std::vector<uint8_t> generateSpatialPath(const DOObject& obj) const;
    
    // 递归插入
    void insertRecursive(BSINode*& node, const std::vector<uint8_t>& path,
                         size_t depth, const DOObject& obj, const Bytes& value);
    
    // 递归查找
    bool findRecursive(BSINode* node, const std::vector<uint8_t>& path,
                       size_t depth, Bytes& outValue) const;
    
    // 范围查询递归实现
    void rangeQueryRecursive(BSINode* node, 
                              int32_t minLat, int32_t maxLat,
                              int32_t minLng, int32_t maxLng,
                              int32_t nodeMinLat, int32_t nodeMaxLat,
                              int32_t nodeMinLng, int32_t nodeMaxLng,
                              size_t depth,
                              std::vector<DOObject>& results) const;
    
    // 递归删除
    void deleteNode(BSINode* node);
    
    // 计算节点哈希
    Hash256 computeNodeHash(BSINode* node) const;
    
    // 收集所有条目
    void collectAllEntries(BSINode* node, 
                           std::vector<std::pair<DOObject, Bytes>>& entries) const;
};

} // namespace merkle

#endif // BSI_TREE_H
