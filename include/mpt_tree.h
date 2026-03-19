#ifndef MPT_TREE_H
#define MPT_TREE_H

#include "types.h"
#include "do_object.h"
#include "utils.h"
#include <vector>
#include <map>

namespace merkle {

// MPT 节点结构
struct MPTNode {
    enum NodeType { LEAF, EXTENSION, BRANCH };
    NodeType type;
    std::vector<uint8_t> path;  // nibble 路径
    Bytes value;                 // 叶节点的值
    MPTNode* children[16] = {nullptr};  // 分支节点的子节点
    
    MPTNode() : type(LEAF) {}
};

// 账户状态 (用于两层 MPT)
struct AccountState {
    Hash256 storageHash;   // 存储树根哈希
    MPTNode* storageRoot = nullptr;  // 存储树根
};

// MPT 树 - 以太坊风格的两层 Merkle Patricia Trie
// 第一层: 账户 Trie (基于 GatewayID 生成的 160-bit 地址)
// 第二层: 存储 Trie (基于 DOID 的 256-bit 键)
class MPTTree {
public:
    MPTTree();
    ~MPTTree();
    
    // 插入 DO 对象
    void insert(const DOObject& obj);
    
    // 精确查找
    bool find(const DOObject& obj, Bytes& outValue) const;
    
    // 通过 DOID 查找
    bool findByDOID(const std::string& doid, Bytes& outValue) const;
    
    // 通过 GatewayID 查找所有 DO
    std::vector<DOObject> findByGatewayId(const std::string& gatewayId) const;
    
    // 空间范围查询 (遍历所有数据进行过滤)
    std::vector<DOObject> rangeQuery(int32_t minLat, int32_t maxLat,
                                      int32_t minLng, int32_t maxLng) const;
    
    // 获取状态根哈希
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
    MPTNode* stateRoot;  // 状态树根
    std::map<Address160, AccountState> accounts;  // 账户状态
    size_t nodeCount;
    size_t totalSize;
    
    // 从 GatewayID 生成账户地址
    Address160 generateAccountAddress(const DOObject& obj) const;
    
    // 从 DOID 生成存储键
    Hash256 generateStorageKey(const DOObject& obj) const;
    
    // 将地址转换为 nibble 序列
    std::vector<uint8_t> addressToNibbles(const Address160& addr) const;
    
    // 将哈希转换为 nibble 序列
    std::vector<uint8_t> hashToNibbles(const Hash256& hash) const;
    
    // 在 Trie 中插入
    void insertIntoTrie(MPTNode*& node, const std::vector<uint8_t>& key, 
                        size_t depth, const Bytes& value);
    
    // 在 Trie 中查找
    bool findInTrie(MPTNode* node, const std::vector<uint8_t>& key, 
                    size_t depth, Bytes& outValue) const;
    
    // 递归删除
    void deleteNode(MPTNode* node);
    
    // 计算节点哈希
    Hash256 computeNodeHash(MPTNode* node) const;
    
    // 查找共同前缀长度
    static size_t commonPrefixLength(const std::vector<uint8_t>& a, 
                                      const std::vector<uint8_t>& b,
                                      size_t startA = 0, size_t startB = 0);
    
    // 收集所有条目
    void collectAllEntries(MPTNode* node, std::vector<uint8_t> prefix,
                           std::vector<std::pair<std::vector<uint8_t>, Bytes>>& entries) const;
    
    // 计算节点数量
    size_t countNodes(MPTNode* node) const;
    
    // 计算树大小
    size_t computeTreeSize(MPTNode* node) const;
};

} // namespace merkle

#endif // MPT_TREE_H
