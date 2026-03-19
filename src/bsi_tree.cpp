#include "bsi_tree.h"
#include "utils.h"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <queue>
#include <cmath>

namespace merkle {

// 构造函数
BSITree::BSITree() {
    root = nullptr;
    nodeCount = 0;
    totalSize = 0;
}

// 析构函数
BSITree::~BSITree() {
    clear();
}

// 获取 DO 对象的中心坐标
// 使用坐标范围的中心点
// 注意：使用 int64_t 避免两个大 int32_t 相加溢出
std::pair<int32_t, int32_t> BSITree::getCenter(const DOObject& obj) const {
    int64_t sumLat = static_cast<int64_t>(obj.metaData.minLatitude) + 
                     static_cast<int64_t>(obj.metaData.maxLatitude);
    int64_t sumLng = static_cast<int64_t>(obj.metaData.minLongitude) + 
                     static_cast<int64_t>(obj.metaData.maxLongitude);
    int32_t centerLat = static_cast<int32_t>(sumLat / 2);
    int32_t centerLng = static_cast<int32_t>(sumLng / 2);
    return {centerLat, centerLng};
}

// 生成 2D 二进制空间路径
// 每一位代表一次空间二分：0=下/左，1=上/右
// 交替处理纬度和经度，生成 Z-order 曲线路径
std::vector<uint8_t> BSITree::generateSpatialPath(const DOObject& obj) const {
    std::vector<uint8_t> path;
    
    auto [centerLat, centerLng] = getCenter(obj);
    
    // 将坐标归一化到正数范围
    // 纬度: -90° to +90° -> 0 to 1,800,000,000
    // 经度: -180° to +180° -> 0 to 3,600,000,000
    uint32_t normLat = static_cast<uint32_t>(static_cast<int64_t>(centerLat) + 900000000LL);
    uint32_t normLng = static_cast<uint32_t>(static_cast<int64_t>(centerLng) + 1800000000LL);
    
    // 生成 32 位深度的空间路径（交替纬度和经度位）
    // 这样可以保持空间局部性
    for (int i = 31; i >= 0; --i) {
        uint8_t latBit = (normLat >> i) & 1;
        uint8_t lngBit = (normLng >> i) & 1;
        path.push_back(latBit);
        path.push_back(lngBit);
    }
    
    return path;
}

// 递归插入
void BSITree::insertRecursive(BSINode*& node, const std::vector<uint8_t>& path,
                               size_t depth, const DOObject& obj, const Bytes& value) {
    if (!node) {
        node = new BSINode();
        nodeCount++;
        totalSize += sizeof(BSINode);
    }
    
    // 到达叶节点深度或路径末尾
    if (depth >= path.size() || depth >= MAX_DEPTH) {
        // 存储数据
        if (node->value.empty()) {
            node->value = value;
            node->doObject = obj;
            totalSize += value.size();
        } else {
            // 如果当前节点已有数据，继续向下分裂
            if (depth < path.size()) {
                uint8_t bit = path[depth];
                insertRecursive(node->children[bit], path, depth + 1, obj, value);
            } else {
                // 已达最大深度，覆盖
                totalSize -= node->value.size();
                node->value = value;
                node->doObject = obj;
                totalSize += value.size();
            }
        }
        return;
    }
    
    // 如果当前节点有值，需要下推
    if (!node->value.empty()) {
        // 为现有数据生成路径
        std::vector<uint8_t> existingPath = generateSpatialPath(node->doObject);
        
        if (existingPath.size() > depth) {
            uint8_t existingBit = existingPath[depth];
            
            // 下推现有数据
            BSINode* existingChild = new BSINode();
            existingChild->value = node->value;
            existingChild->doObject = node->doObject;
            nodeCount++;
            totalSize += sizeof(BSINode);
            
            node->children[existingBit] = existingChild;
            node->value.clear();
            totalSize -= node->value.size();
        }
    }
    
    // 继续向下插入
    uint8_t bit = path[depth];
    insertRecursive(node->children[bit], path, depth + 1, obj, value);
}

// 递归查找
bool BSITree::findRecursive(BSINode* node, const std::vector<uint8_t>& path,
                             size_t depth, Bytes& outValue) const {
    if (!node) return false;
    
    // 检查当前节点是否有值
    if (!node->value.empty()) {
        outValue = node->value;
        return true;
    }
    
    // 继续向下查找
    if (depth < path.size()) {
        uint8_t bit = path[depth];
        return findRecursive(node->children[bit], path, depth + 1, outValue);
    }
    
    return false;
}

// 区域范围查询 - 递归实现
void BSITree::rangeQueryRecursive(BSINode* node, 
                                   int32_t minLat, int32_t maxLat,
                                   int32_t minLng, int32_t maxLng,
                                   int32_t nodeMinLat, int32_t nodeMaxLat,
                                   int32_t nodeMinLng, int32_t nodeMaxLng,
                                   size_t depth,
                                   std::vector<DOObject>& results) const {
    if (!node) return;
    
    // 检查当前节点的空间范围是否与查询范围相交
    if (nodeMaxLat < minLat || nodeMinLat > maxLat ||
        nodeMaxLng < minLng || nodeMinLng > maxLng) {
        return; // 不相交，剪枝
    }
    
    // 如果当前节点有值，检查是否在范围内
    if (!node->value.empty()) {
        auto [centerLat, centerLng] = getCenter(node->doObject);
        
        if (centerLat >= minLat && centerLat <= maxLat &&
            centerLng >= minLng && centerLng <= maxLng) {
            results.push_back(node->doObject);
        }
    }
    
    // 递归查询子节点
    if (depth < MAX_DEPTH) {
        bool isLatLevel = (depth % 2 == 0);
        
        if (isLatLevel) {
            // 使用 int64_t 避免溢出
            int32_t midLat = static_cast<int32_t>((static_cast<int64_t>(nodeMinLat) + 
                                                    static_cast<int64_t>(nodeMaxLat)) / 2);
            
            // 左子树（下半部分纬度）
            rangeQueryRecursive(node->children[0], minLat, maxLat, minLng, maxLng,
                               nodeMinLat, midLat, nodeMinLng, nodeMaxLng,
                               depth + 1, results);
            
            // 右子树（上半部分纬度）
            rangeQueryRecursive(node->children[1], minLat, maxLat, minLng, maxLng,
                               midLat, nodeMaxLat, nodeMinLng, nodeMaxLng,
                               depth + 1, results);
        } else {
            // 使用 int64_t 避免溢出
            int32_t midLng = static_cast<int32_t>((static_cast<int64_t>(nodeMinLng) + 
                                                    static_cast<int64_t>(nodeMaxLng)) / 2);
            
            // 左子树（左半部分经度）
            rangeQueryRecursive(node->children[0], minLat, maxLat, minLng, maxLng,
                               nodeMinLat, nodeMaxLat, nodeMinLng, midLng,
                               depth + 1, results);
            
            // 右子树（右半部分经度）
            rangeQueryRecursive(node->children[1], minLat, maxLat, minLng, maxLng,
                               nodeMinLat, nodeMaxLat, midLng, nodeMaxLng,
                               depth + 1, results);
        }
    }
}

// 递归删除节点
void BSITree::deleteNode(BSINode* node) {
    if (!node) return;
    
    deleteNode(node->children[0]);
    deleteNode(node->children[1]);
    delete node;
}

// 计算节点哈希
Hash256 BSITree::computeNodeHash(BSINode* node) const {
    if (!node) {
        return Hash256{};
    }
    
    Bytes data;
    
    // 添加子节点哈希
    Hash256 leftHash = computeNodeHash(node->children[0]);
    Hash256 rightHash = computeNodeHash(node->children[1]);
    
    data.insert(data.end(), leftHash.begin(), leftHash.end());
    data.insert(data.end(), rightHash.begin(), rightHash.end());
    
    // 添加当前节点的值
    if (!node->value.empty()) {
        data.insert(data.end(), node->value.begin(), node->value.end());
    }
    
    return sha256(data);
}

// 收集所有条目
void BSITree::collectAllEntries(BSINode* node, 
                                 std::vector<std::pair<DOObject, Bytes>>& entries) const {
    if (!node) return;
    
    if (!node->value.empty()) {
        entries.push_back({node->doObject, node->value});
    }
    
    collectAllEntries(node->children[0], entries);
    collectAllEntries(node->children[1], entries);
}

// 公共接口实现
void BSITree::insert(const DOObject& obj) {
    std::vector<uint8_t> path = generateSpatialPath(obj);
    Bytes value = obj.toRLP();
    insertRecursive(root, path, 0, obj, value);
}

bool BSITree::find(const DOObject& obj, Bytes& outValue) const {
    std::vector<uint8_t> path = generateSpatialPath(obj);
    return findRecursive(root, path, 0, outValue);
}

// 区域范围查询
std::vector<DOObject> BSITree::rangeQuery(int32_t minLat, int32_t maxLat,
                                           int32_t minLng, int32_t maxLng) const {
    std::vector<DOObject> results;
    
    // 由于 BSI 使用 Z-order 曲线，范围查询需要遍历
    // 这里使用简单的遍历方式，检查每个叶节点
    std::vector<std::pair<DOObject, Bytes>> entries;
    collectAllEntries(root, entries);
    
    for (const auto& entry : entries) {
        const DOObject& obj = entry.first;
        
        // 计算 DO 的中心坐标
        int64_t sumLat = static_cast<int64_t>(obj.metaData.minLatitude) + 
                         static_cast<int64_t>(obj.metaData.maxLatitude);
        int64_t sumLng = static_cast<int64_t>(obj.metaData.minLongitude) + 
                         static_cast<int64_t>(obj.metaData.maxLongitude);
        int32_t centerLat = static_cast<int32_t>(sumLat / 2);
        int32_t centerLng = static_cast<int32_t>(sumLng / 2);
        
        // 检查是否在查询范围内
        if (centerLat >= minLat && centerLat <= maxLat &&
            centerLng >= minLng && centerLng <= maxLng) {
            results.push_back(obj);
        }
    }
    
    return results;
}

// 时间范围查询
std::vector<DOObject> BSITree::timeRangeQuery(time_t startMin, time_t startMax,
                                               time_t endMin, time_t endMax) const {
    std::vector<DOObject> results;
    
    std::vector<std::pair<DOObject, Bytes>> entries;
    collectAllEntries(root, entries);
    
    for (const auto& entry : entries) {
        const DOObject& obj = entry.first;
        if (obj.metaData.startTime >= startMin && obj.metaData.startTime <= startMax &&
            obj.metaData.endTime >= endMin && obj.metaData.endTime <= endMax) {
            results.push_back(obj);
        }
    }
    
    return results;
}

// 组合时空查询
std::vector<DOObject> BSITree::spatioTemporalQuery(int32_t minLat, int32_t maxLat,
                                                    int32_t minLng, int32_t maxLng,
                                                    time_t startMin, time_t startMax,
                                                    time_t endMin, time_t endMax) const {
    // 先做空间查询
    std::vector<DOObject> spatialResults = rangeQuery(minLat, maxLat, minLng, maxLng);
    
    // 再过滤时间范围
    std::vector<DOObject> results;
    for (const auto& obj : spatialResults) {
        if (obj.metaData.startTime >= startMin && obj.metaData.startTime <= startMax &&
            obj.metaData.endTime >= endMin && obj.metaData.endTime <= endMax) {
            results.push_back(obj);
        }
    }
    
    return results;
}

Hash256 BSITree::getRootHash() const {
    return computeNodeHash(root);
}

size_t BSITree::getNodeCount() const {
    return nodeCount;
}

size_t BSITree::getTotalSize() const {
    return totalSize;
}

void BSITree::clear() {
    deleteNode(root);
    root = nullptr;
    nodeCount = 0;
    totalSize = 0;
}

void BSITree::printTree() const {
    std::cout << "BSI Tree (2D Binary Spatial Index):" << std::endl;
    std::cout << "  Node count: " << nodeCount << std::endl;
    std::cout << "  Total size: " << totalSize << " bytes" << std::endl;
    
    Hash256 rootHash = getRootHash();
    std::cout << "  Root hash: " << bytesToHex(rootHash) << std::endl;
}

} // namespace merkle
