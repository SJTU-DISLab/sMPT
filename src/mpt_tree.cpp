#include "mpt_tree.h"
#include "utils.h"
#include <algorithm>
#include <cstring>
#include <iostream>

namespace merkle {

// 构造函数
MPTTree::MPTTree() {
    stateRoot = nullptr;
    nodeCount = 0;
    totalSize = 0;
}

// 析构函数
MPTTree::~MPTTree() {
    clear();
}

// 从 GatewayID 生成 160-bit 账户地址
Address160 MPTTree::generateAccountAddress(const DOObject& obj) const {
    Bytes gatewayIdBytes(obj.gatewayId.begin(), obj.gatewayId.end());
    Hash256 hash = sha256(gatewayIdBytes);
    
    Address160 addr;
    std::copy(hash.begin(), hash.begin() + 20, addr.begin());
    return addr;
}

// 从 DOID 生成 256-bit 存储键
Hash256 MPTTree::generateStorageKey(const DOObject& obj) const {
    return obj.getDOIDHash();
}

// 将地址转换为 nibble 序列
std::vector<uint8_t> MPTTree::addressToNibbles(const Address160& addr) const {
    std::vector<uint8_t> nibbles;
    nibbles.reserve(40);
    
    for (uint8_t byte : addr) {
        nibbles.push_back((byte >> 4) & 0x0F);
        nibbles.push_back(byte & 0x0F);
    }
    
    return nibbles;
}

// 将哈希转换为 nibble 序列
std::vector<uint8_t> MPTTree::hashToNibbles(const Hash256& hash) const {
    std::vector<uint8_t> nibbles;
    nibbles.reserve(64);
    
    for (uint8_t byte : hash) {
        nibbles.push_back((byte >> 4) & 0x0F);
        nibbles.push_back(byte & 0x0F);
    }
    
    return nibbles;
}

// 查找共同前缀长度
size_t MPTTree::commonPrefixLength(const std::vector<uint8_t>& a, 
                                    const std::vector<uint8_t>& b,
                                    size_t startA, size_t startB) {
    size_t len = 0;
    while (startA + len < a.size() && startB + len < b.size() && 
           a[startA + len] == b[startB + len]) {
        ++len;
    }
    return len;
}

// 在 Trie 中插入
void MPTTree::insertIntoTrie(MPTNode*& node, const std::vector<uint8_t>& key, 
                              size_t depth, const Bytes& value) {
    if (!node) {
        node = new MPTNode();
        node->type = MPTNode::LEAF;
        node->path.assign(key.begin() + depth, key.end());
        node->value = value;
        nodeCount++;
        totalSize += sizeof(MPTNode) + node->path.size() + value.size();
        return;
    }
    
    if (node->type == MPTNode::LEAF) {
        std::vector<uint8_t> existingFullKey;
        existingFullKey.assign(key.begin(), key.begin() + depth);
        existingFullKey.insert(existingFullKey.end(), node->path.begin(), node->path.end());
        
        size_t commonLen = commonPrefixLength(existingFullKey, key, depth, depth);
        
        if (commonLen == key.size() - depth && commonLen == node->path.size()) {
            totalSize -= node->value.size();
            node->value = value;
            totalSize += value.size();
            return;
        }
        
        MPTNode* branch = new MPTNode();
        branch->type = MPTNode::BRANCH;
        nodeCount++;
        totalSize += sizeof(MPTNode);
        
        Bytes oldValue = node->value;
        std::vector<uint8_t> oldPath = node->path;
        
        if (commonLen > 0) {
            node->type = MPTNode::EXTENSION;
            node->path.assign(key.begin() + depth, key.begin() + depth + commonLen);
            node->value.clear();
            node->children[0] = branch;
        } else {
            delete node;
            nodeCount--;
            node = branch;
        }
        
        size_t oldIndex = (depth + commonLen < existingFullKey.size()) ? 
                          existingFullKey[depth + commonLen] : 16;
        size_t newIndex = (depth + commonLen < key.size()) ? 
                          key[depth + commonLen] : 16;
        
        if (oldIndex < 16) {
            MPTNode* oldLeaf = new MPTNode();
            oldLeaf->type = MPTNode::LEAF;
            oldLeaf->path.assign(existingFullKey.begin() + depth + commonLen + 1, existingFullKey.end());
            oldLeaf->value = oldValue;
            branch->children[oldIndex] = oldLeaf;
            nodeCount++;
            totalSize += sizeof(MPTNode) + oldLeaf->path.size() + oldValue.size();
        } else {
            branch->value = oldValue;
            totalSize += oldValue.size();
        }
        
        if (newIndex < 16) {
            MPTNode* newLeaf = new MPTNode();
            newLeaf->type = MPTNode::LEAF;
            newLeaf->path.assign(key.begin() + depth + commonLen + 1, key.end());
            newLeaf->value = value;
            branch->children[newIndex] = newLeaf;
            nodeCount++;
            totalSize += sizeof(MPTNode) + newLeaf->path.size() + value.size();
        } else {
            branch->value = value;
            totalSize += value.size();
        }
        
        return;
    }
    
    if (node->type == MPTNode::EXTENSION) {
        size_t commonLen = commonPrefixLength(node->path, key, 0, depth);
        
        if (commonLen == node->path.size()) {
            insertIntoTrie(node->children[0], key, depth + commonLen, value);
            return;
        }
        
        MPTNode* branch = new MPTNode();
        branch->type = MPTNode::BRANCH;
        nodeCount++;
        totalSize += sizeof(MPTNode);
        
        if (commonLen < node->path.size()) {
            size_t extIndex = node->path[commonLen];
            if (commonLen + 1 < node->path.size()) {
                MPTNode* newExt = new MPTNode();
                newExt->type = MPTNode::EXTENSION;
                newExt->path.assign(node->path.begin() + commonLen + 1, node->path.end());
                newExt->children[0] = node->children[0];
                branch->children[extIndex] = newExt;
                nodeCount++;
                totalSize += sizeof(MPTNode) + newExt->path.size();
            } else {
                branch->children[extIndex] = node->children[0];
            }
        }
        
        size_t newIndex = (depth + commonLen < key.size()) ? key[depth + commonLen] : 16;
        if (newIndex < 16) {
            MPTNode* newLeaf = new MPTNode();
            newLeaf->type = MPTNode::LEAF;
            newLeaf->path.assign(key.begin() + depth + commonLen + 1, key.end());
            newLeaf->value = value;
            branch->children[newIndex] = newLeaf;
            nodeCount++;
            totalSize += sizeof(MPTNode) + newLeaf->path.size() + value.size();
        } else {
            branch->value = value;
            totalSize += value.size();
        }
        
        if (commonLen > 0) {
            node->path.resize(commonLen);
            node->children[0] = branch;
        } else {
            node->type = MPTNode::BRANCH;
            node->path.clear();
            *node = *branch;
            delete branch;
            nodeCount--;
        }
        
        return;
    }
    
    if (node->type == MPTNode::BRANCH) {
        if (depth >= key.size()) {
            totalSize -= node->value.size();
            node->value = value;
            totalSize += value.size();
            return;
        }
        
        uint8_t index = key[depth];
        insertIntoTrie(node->children[index], key, depth + 1, value);
    }
}

// 在 Trie 中查找
bool MPTTree::findInTrie(MPTNode* node, const std::vector<uint8_t>& key, 
                          size_t depth, Bytes& outValue) const {
    if (!node) return false;
    
    if (node->type == MPTNode::LEAF) {
        if (key.size() - depth == node->path.size()) {
            bool match = true;
            for (size_t i = 0; i < node->path.size() && match; ++i) {
                if (key[depth + i] != node->path[i]) match = false;
            }
            if (match) {
                outValue = node->value;
                return true;
            }
        }
        return false;
    }
    
    if (node->type == MPTNode::EXTENSION) {
        if (depth + node->path.size() > key.size()) return false;
        
        for (size_t i = 0; i < node->path.size(); ++i) {
            if (key[depth + i] != node->path[i]) return false;
        }
        
        return findInTrie(node->children[0], key, depth + node->path.size(), outValue);
    }
    
    if (node->type == MPTNode::BRANCH) {
        if (depth >= key.size()) {
            if (!node->value.empty()) {
                outValue = node->value;
                return true;
            }
            return false;
        }
        
        uint8_t index = key[depth];
        return findInTrie(node->children[index], key, depth + 1, outValue);
    }
    
    return false;
}

// 删除节点
void MPTTree::deleteNode(MPTNode* node) {
    if (!node) return;
    
    for (int i = 0; i < 16; ++i) {
        deleteNode(node->children[i]);
    }
    
    delete node;
}

// 计算节点哈希
Hash256 MPTTree::computeNodeHash(MPTNode* node) const {
    if (!node) {
        Hash256 emptyHash;
        emptyHash.fill(0);
        return emptyHash;
    }
    
    Bytes data;
    
    if (node->type == MPTNode::LEAF) {
        data.push_back(0x00);
        data.insert(data.end(), node->path.begin(), node->path.end());
        data.insert(data.end(), node->value.begin(), node->value.end());
    } else if (node->type == MPTNode::EXTENSION) {
        data.push_back(0x01);
        data.insert(data.end(), node->path.begin(), node->path.end());
        Hash256 childHash = computeNodeHash(node->children[0]);
        data.insert(data.end(), childHash.begin(), childHash.end());
    } else if (node->type == MPTNode::BRANCH) {
        data.push_back(0x02);
        for (int i = 0; i < 16; ++i) {
            if (node->children[i]) {
                Hash256 childHash = computeNodeHash(node->children[i]);
                data.insert(data.end(), childHash.begin(), childHash.end());
            } else {
                data.insert(data.end(), 32, 0x00);
            }
        }
        data.insert(data.end(), node->value.begin(), node->value.end());
    }
    
    return sha256(data);
}

// 公共接口实现
void MPTTree::insert(const DOObject& obj) {
    Address160 accountAddr = generateAccountAddress(obj);
    Hash256 storageKey = generateStorageKey(obj);
    
    std::vector<uint8_t> accountNibbles = addressToNibbles(accountAddr);
    
    AccountState* account = nullptr;
    auto it = accounts.find(accountAddr);
    if (it != accounts.end()) {
        account = &(it->second);
    } else {
        accounts[accountAddr] = AccountState();
        account = &accounts[accountAddr];
    }
    
    std::vector<uint8_t> storageNibbles = hashToNibbles(storageKey);
    Bytes value = obj.toRLP();
    
    insertIntoTrie(account->storageRoot, storageNibbles, 0, value);
    
    account->storageHash = computeNodeHash(account->storageRoot);
    
    Bytes accountValue;
    accountValue.insert(accountValue.end(), account->storageHash.begin(), account->storageHash.end());
    insertIntoTrie(stateRoot, accountNibbles, 0, accountValue);
}

bool MPTTree::find(const DOObject& obj, Bytes& outValue) const {
    Address160 accountAddr = generateAccountAddress(obj);
    Hash256 storageKey = generateStorageKey(obj);
    
    auto it = accounts.find(accountAddr);
    if (it == accounts.end()) {
        return false;
    }
    
    std::vector<uint8_t> storageNibbles = hashToNibbles(storageKey);
    return findInTrie(it->second.storageRoot, storageNibbles, 0, outValue);
}

// 通过 DOID 查找
bool MPTTree::findByDOID(const std::string& doid, Bytes& outValue) const {
    for (const auto& accountPair : accounts) {
        std::vector<std::pair<std::vector<uint8_t>, Bytes>> entries;
        collectAllEntries(accountPair.second.storageRoot, {}, entries);
        
        for (const auto& entry : entries) {
            DOObject obj = DOObject::fromRLP(entry.second);
            if (obj.doid == doid) {
                outValue = entry.second;
                return true;
            }
        }
    }
    return false;
}

// 通过 GatewayID 查找所有 DO
std::vector<DOObject> MPTTree::findByGatewayId(const std::string& gatewayId) const {
    std::vector<DOObject> results;
    
    Bytes gatewayIdBytes(gatewayId.begin(), gatewayId.end());
    Hash256 hash = sha256(gatewayIdBytes);
    Address160 accountAddr;
    std::copy(hash.begin(), hash.begin() + 20, accountAddr.begin());
    
    auto it = accounts.find(accountAddr);
    if (it == accounts.end()) {
        return results;
    }
    
    std::vector<std::pair<std::vector<uint8_t>, Bytes>> entries;
    collectAllEntries(it->second.storageRoot, {}, entries);
    
    for (const auto& entry : entries) {
        DOObject obj = DOObject::fromRLP(entry.second);
        if (!obj.doid.empty()) {
            results.push_back(obj);
        }
    }
    
    return results;
}

// 空间范围查询 (遍历所有账户和存储)
std::vector<DOObject> MPTTree::rangeQuery(int32_t minLat, int32_t maxLat,
                                           int32_t minLng, int32_t maxLng) const {
    std::vector<DOObject> results;
    
    // 遍历所有账户
    for (const auto& accountPair : accounts) {
        std::vector<std::pair<std::vector<uint8_t>, Bytes>> entries;
        collectAllEntries(accountPair.second.storageRoot, {}, entries);
        
        // 检查每个 DO 对象的空间范围
        for (const auto& entry : entries) {
            DOObject obj = DOObject::fromRLP(entry.second);
            if (obj.doid.empty()) continue;
            
            // 计算 DO 的中心坐标
            int64_t centerLat = (static_cast<int64_t>(obj.metaData.minLatitude) + 
                                 static_cast<int64_t>(obj.metaData.maxLatitude)) / 2;
            int64_t centerLng = (static_cast<int64_t>(obj.metaData.minLongitude) + 
                                 static_cast<int64_t>(obj.metaData.maxLongitude)) / 2;
            
            // 检查是否在查询范围内
            if (centerLat >= minLat && centerLat <= maxLat &&
                centerLng >= minLng && centerLng <= maxLng) {
                results.push_back(obj);
            }
        }
    }
    
    return results;
}

// 收集所有条目
void MPTTree::collectAllEntries(MPTNode* node, std::vector<uint8_t> prefix,
                                 std::vector<std::pair<std::vector<uint8_t>, Bytes>>& entries) const {
    if (!node) return;
    
    if (node->type == MPTNode::LEAF) {
        std::vector<uint8_t> fullKey = prefix;
        fullKey.insert(fullKey.end(), node->path.begin(), node->path.end());
        entries.push_back({fullKey, node->value});
    } else if (node->type == MPTNode::EXTENSION) {
        std::vector<uint8_t> newPrefix = prefix;
        newPrefix.insert(newPrefix.end(), node->path.begin(), node->path.end());
        collectAllEntries(node->children[0], newPrefix, entries);
    } else if (node->type == MPTNode::BRANCH) {
        if (!node->value.empty()) {
            entries.push_back({prefix, node->value});
        }
        for (int i = 0; i < 16; ++i) {
            if (node->children[i]) {
                std::vector<uint8_t> newPrefix = prefix;
                newPrefix.push_back(i);
                collectAllEntries(node->children[i], newPrefix, entries);
            }
        }
    }
}

Hash256 MPTTree::getRootHash() const {
    return computeNodeHash(stateRoot);
}

size_t MPTTree::getNodeCount() const {
    size_t total = nodeCount;
    for (const auto& accountPair : accounts) {
        total += countNodes(accountPair.second.storageRoot);
    }
    return total;
}

size_t MPTTree::countNodes(MPTNode* node) const {
    if (!node) return 0;
    
    size_t count = 1;
    for (int i = 0; i < 16; ++i) {
        count += countNodes(node->children[i]);
    }
    return count;
}

size_t MPTTree::getTotalSize() const {
    size_t total = totalSize;
    for (const auto& accountPair : accounts) {
        total += computeTreeSize(accountPair.second.storageRoot);
    }
    return total;
}

size_t MPTTree::computeTreeSize(MPTNode* node) const {
    if (!node) return 0;
    
    size_t size = sizeof(MPTNode) + node->path.size() + node->value.size();
    for (int i = 0; i < 16; ++i) {
        size += computeTreeSize(node->children[i]);
    }
    return size;
}

void MPTTree::clear() {
    deleteNode(stateRoot);
    stateRoot = nullptr;
    
    for (auto& accountPair : accounts) {
        deleteNode(accountPair.second.storageRoot);
    }
    accounts.clear();
    
    nodeCount = 0;
    totalSize = 0;
}

void MPTTree::printTree() const {
    std::cout << "MPT Tree (Two-Layer):" << std::endl;
    std::cout << "  Account count: " << accounts.size() << std::endl;
    std::cout << "  Total node count: " << getNodeCount() << std::endl;
    std::cout << "  Total size: " << getTotalSize() << " bytes" << std::endl;
    
    Hash256 rootHash = getRootHash();
    std::cout << "  State root hash: " << bytesToHex(rootHash) << std::endl;
}

} // namespace merkle
