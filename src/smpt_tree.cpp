#include "smpt_tree.h"
#include "utils.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <iomanip>

namespace merkle {

// 构造函数
sMPTTree::sMPTTree() {
    root = nullptr;
    nodeCount = 0;
    totalSize = 0;
}

// 析构函数
sMPTTree::~sMPTTree() {
    clear();
}

// 初始化哈希映射表 - 预定义城市和行政区
void sMPTTree::initHashMaps() {
    // 注册数据格式
    registerDataFormat("BSM", 0x01);
    registerDataFormat("MAP", 0x02);
    registerDataFormat("SPAT", 0x03);
    registerDataFormat("RSI", 0x04);
    registerDataFormat("RSM", 0x05);
    
    // 注册城市 (2 nibbles = 0x00 - 0xFF)
    // 上海及其行政区
    registerCity("Shanghai", 0x02, 304000000, 317000000, 1208000000, 1222000000);
    registerDistrict("Shanghai", "Minhang", 0x06, 309000000, 312000000, 1212000000, 1216000000);
    registerDistrict("Shanghai", "Pudong", 0x01, 310000000, 315000000, 1214000000, 1220000000);
    registerDistrict("Shanghai", "Xuhui", 0x02, 310000000, 312000000, 1213000000, 1215000000);
    registerDistrict("Shanghai", "Huangpu", 0x03, 311000000, 313000000, 1214000000, 1216000000);
    registerDistrict("Shanghai", "Jing'an", 0x04, 311500000, 313000000, 1214000000, 1216000000);
    registerDistrict("Shanghai", "Putuo", 0x05, 312000000, 314000000, 1213000000, 1215000000);
    registerDistrict("Shanghai", "Yangpu", 0x07, 312000000, 314000000, 1215000000, 1218000000);
    registerDistrict("Shanghai", "Hongkou", 0x08, 312000000, 313500000, 1215000000, 1217000000);
    registerDistrict("Shanghai", "Baoshan", 0x09, 313000000, 316000000, 1212000000, 1216000000);
    registerDistrict("Shanghai", "Jiading", 0x0A, 312000000, 315000000, 1210000000, 1214000000);
    registerDistrict("Shanghai", "Songjiang", 0x0B, 308000000, 312000000, 1208000000, 1213000000);
    registerDistrict("Shanghai", "Qingpu", 0x0C, 309000000, 313000000, 1207000000, 1212000000);
    registerDistrict("Shanghai", "Fengxian", 0x0D, 306000000, 309000000, 1212000000, 1217000000);
    registerDistrict("Shanghai", "Jinshan", 0x0E, 305000000, 308000000, 1208000000, 1214000000);
    registerDistrict("Shanghai", "Chongming", 0x0F, 314000000, 318000000, 1213000000, 1222000000);
    
    // 北京及其行政区
    registerCity("Beijing", 0x01, 395000000, 410000000, 1155000000, 1175000000);
    registerDistrict("Beijing", "Haidian", 0x01, 398000000, 402000000, 1160000000, 1165000000);
    registerDistrict("Beijing", "Chaoyang", 0x02, 398000000, 402000000, 1164000000, 1170000000);
    registerDistrict("Beijing", "Dongcheng", 0x03, 398500000, 400500000, 1163000000, 1165000000);
    registerDistrict("Beijing", "Xicheng", 0x04, 398500000, 400500000, 1162000000, 1164000000);
    registerDistrict("Beijing", "Fengtai", 0x05, 396000000, 399000000, 1160000000, 1165000000);
    registerDistrict("Beijing", "Shijingshan", 0x06, 398000000, 400000000, 1158000000, 1162000000);
    registerDistrict("Beijing", "Tongzhou", 0x07, 396000000, 400000000, 1165000000, 1172000000);
    registerDistrict("Beijing", "Daxing", 0x08, 393000000, 398000000, 1160000000, 1168000000);
    
    // 深圳及其行政区
    registerCity("Shenzhen", 0x03, 223000000, 228000000, 1135000000, 1145000000);
    registerDistrict("Shenzhen", "Nanshan", 0x01, 224000000, 226000000, 1136000000, 1140000000);
    registerDistrict("Shenzhen", "Futian", 0x02, 224500000, 226000000, 1140000000, 1143000000);
    registerDistrict("Shenzhen", "Luohu", 0x03, 224500000, 226000000, 1142000000, 1145000000);
    registerDistrict("Shenzhen", "Baoan", 0x04, 225000000, 228000000, 1135000000, 1140000000);
    registerDistrict("Shenzhen", "Longgang", 0x05, 224000000, 227000000, 1142000000, 1145000000);
    
    // 广州及其行政区
    registerCity("Guangzhou", 0x04, 228000000, 238000000, 1130000000, 1140000000);
    registerDistrict("Guangzhou", "Tianhe", 0x01, 231000000, 234000000, 1133000000, 1136000000);
    registerDistrict("Guangzhou", "Yuexiu", 0x02, 231500000, 233500000, 1132000000, 1134000000);
    registerDistrict("Guangzhou", "Haizhu", 0x03, 230000000, 232000000, 1132000000, 1135000000);
    registerDistrict("Guangzhou", "Panyu", 0x04, 228000000, 231000000, 1132000000, 1137000000);
    
    // 杭州及其行政区
    registerCity("Hangzhou", 0x05, 298000000, 305000000, 1195000000, 1205000000);
    registerDistrict("Hangzhou", "Xihu", 0x01, 301000000, 303000000, 1199000000, 1202000000);
    registerDistrict("Hangzhou", "Shangcheng", 0x02, 301500000, 303000000, 1201000000, 1203000000);
    registerDistrict("Hangzhou", "Gongshu", 0x03, 302000000, 304000000, 1199000000, 1202000000);
    registerDistrict("Hangzhou", "Binjiang", 0x04, 300000000, 302000000, 1200000000, 1203000000);
    
    // 南京及其行政区
    registerCity("Nanjing", 0x06, 315000000, 325000000, 1180000000, 1195000000);
    registerDistrict("Nanjing", "Xuanwu", 0x01, 320000000, 322000000, 1187000000, 1190000000);
    registerDistrict("Nanjing", "Qinhuai", 0x02, 319000000, 321000000, 1186000000, 1189000000);
    registerDistrict("Nanjing", "Jianye", 0x03, 319000000, 321000000, 1184000000, 1187000000);
    registerDistrict("Nanjing", "Gulou", 0x04, 320000000, 322000000, 1185000000, 1188000000);
    
    // 苏州及其行政区
    registerCity("Suzhou", 0x07, 310000000, 320000000, 1200000000, 1215000000);
    registerDistrict("Suzhou", "Gusu", 0x01, 312000000, 314000000, 1204000000, 1207000000);
    registerDistrict("Suzhou", "Wuzhong", 0x02, 310000000, 313000000, 1202000000, 1207000000);
    registerDistrict("Suzhou", "Xiangcheng", 0x03, 313000000, 316000000, 1204000000, 1208000000);
    
    // 成都及其行政区
    registerCity("Chengdu", 0x08, 303000000, 312000000, 1035000000, 1048000000);
    registerDistrict("Chengdu", "Jinjiang", 0x01, 305000000, 307000000, 1040000000, 1043000000);
    registerDistrict("Chengdu", "Wuhou", 0x02, 304500000, 306500000, 1038000000, 1041000000);
    registerDistrict("Chengdu", "Qingyang", 0x03, 305500000, 307500000, 1038000000, 1041000000);
    registerDistrict("Chengdu", "Jinniu", 0x04, 306000000, 308000000, 1039000000, 1042000000);
    
    // 重庆及其行政区
    registerCity("Chongqing", 0x09, 285000000, 320000000, 1055000000, 1105000000);
    registerDistrict("Chongqing", "Yuzhong", 0x01, 293000000, 295000000, 1065000000, 1068000000);
    registerDistrict("Chongqing", "Jiangbei", 0x02, 294000000, 297000000, 1065000000, 1070000000);
    registerDistrict("Chongqing", "Nan'an", 0x03, 291000000, 294000000, 1065000000, 1070000000);
    
    // 武汉及其行政区
    registerCity("Wuhan", 0x0A, 298000000, 312000000, 1135000000, 1150000000);
    registerDistrict("Wuhan", "Wuchang", 0x01, 303000000, 306000000, 1140000000, 1144000000);
    registerDistrict("Wuhan", "Hankou", 0x02, 304000000, 307000000, 1138000000, 1142000000);
    registerDistrict("Wuhan", "Hanyang", 0x03, 303000000, 306000000, 1137000000, 1141000000);
    
    // 西安及其行政区
    registerCity("Xi'an", 0x0B, 338000000, 348000000, 1085000000, 1095000000);
    registerDistrict("Xi'an", "Yanta", 0x01, 340000000, 343000000, 1088000000, 1091000000);
    registerDistrict("Xi'an", "Beilin", 0x02, 341000000, 343000000, 1088000000, 1090000000);
    registerDistrict("Xi'an", "Xincheng", 0x03, 341500000, 343500000, 1089000000, 1091000000);
    
    // 天津及其行政区
    registerCity("Tianjin", 0x0C, 388000000, 402000000, 1165000000, 1182000000);
    registerDistrict("Tianjin", "Heping", 0x01, 391000000, 393000000, 1172000000, 1175000000);
    registerDistrict("Tianjin", "Nankai", 0x02, 391000000, 393000000, 1170000000, 1173000000);
    registerDistrict("Tianjin", "Hexi", 0x03, 390000000, 392000000, 1171000000, 1174000000);
    
    // 青岛及其行政区
    registerCity("Qingdao", 0x0D, 355000000, 372000000, 1195000000, 1215000000);
    registerDistrict("Qingdao", "Shinan", 0x01, 360000000, 362000000, 1202000000, 1205000000);
    registerDistrict("Qingdao", "Shibei", 0x02, 361000000, 363000000, 1202000000, 1205000000);
    registerDistrict("Qingdao", "Laoshan", 0x03, 360000000, 363000000, 1204000000, 1208000000);
    
    // 郑州及其行政区
    registerCity("Zhengzhou", 0x0E, 343000000, 350000000, 1130000000, 1145000000);
    registerDistrict("Zhengzhou", "Zhongyuan", 0x01, 346000000, 348000000, 1133000000, 1136000000);
    registerDistrict("Zhengzhou", "Jinshui", 0x02, 346500000, 348500000, 1135000000, 1138000000);
    registerDistrict("Zhengzhou", "Erqi", 0x03, 345500000, 347500000, 1134000000, 1137000000);
    
    // 长沙及其行政区
    registerCity("Changsha", 0x0F, 278000000, 285000000, 1125000000, 1140000000);
    registerDistrict("Changsha", "Furong", 0x01, 280000000, 282000000, 1130000000, 1132000000);
    registerDistrict("Changsha", "Tianxin", 0x02, 279000000, 281000000, 1128000000, 1131000000);
    registerDistrict("Changsha", "Yuelu", 0x03, 280000000, 283000000, 1127000000, 1130000000);
}

// 注册城市
void sMPTTree::registerCity(const std::string& cityName, uint8_t code,
                            int32_t minLat, int32_t maxLat, int32_t minLng, int32_t maxLng) {
    RegionInfo info;
    info.cityCode = code;
    info.districtCode = 0x00;
    info.cityName = cityName;
    info.districtName = "";
    info.minLat = minLat;
    info.maxLat = maxLat;
    info.minLng = minLng;
    info.maxLng = maxLng;
    cityMap[cityName] = info;
}

// 注册行政区
void sMPTTree::registerDistrict(const std::string& cityName, const std::string& districtName, uint8_t code,
                                int32_t minLat, int32_t maxLat, int32_t minLng, int32_t maxLng) {
    auto cityIt = cityMap.find(cityName);
    if (cityIt == cityMap.end()) return;
    
    RegionInfo info;
    info.cityCode = cityIt->second.cityCode;
    info.districtCode = code;
    info.cityName = cityName;
    info.districtName = districtName;
    info.minLat = minLat;
    info.maxLat = maxLat;
    info.minLng = minLng;
    info.maxLng = maxLng;
    
    std::string key = cityName + "_" + districtName;
    districtMap[key] = info;
}

// 注册网关
void sMPTTree::registerGateway(const std::string& gatewayId, const std::string& cityName,
                               const std::string& districtName) {
    auto cityIt = cityMap.find(cityName);
    if (cityIt == cityMap.end()) return;
    
    std::string districtKey = cityName + "_" + districtName;
    auto districtIt = districtMap.find(districtKey);
    uint8_t districtCode = (districtIt != districtMap.end()) ? districtIt->second.districtCode : 0x00;
    
    GatewayInfo info;
    info.gatewayId = gatewayId;
    info.cityCode = cityIt->second.cityCode;
    info.districtCode = districtCode;
    info.areaHash = getGatewayAreaHash(gatewayId);
    gatewayMap[gatewayId] = info;
}

// 注册数据格式
void sMPTTree::registerDataFormat(const std::string& formatName, uint8_t code) {
    DataFormatInfo info;
    info.formatName = formatName;
    info.formatCode = code;
    dataFormatMap[formatName] = info;
}

// 根据坐标查找城市
uint8_t sMPTTree::findCityByCoord(int32_t lat, int32_t lng) const {
    for (const auto& pair : cityMap) {
        const RegionInfo& info = pair.second;
        if (lat >= info.minLat && lat <= info.maxLat &&
            lng >= info.minLng && lng <= info.maxLng) {
            return info.cityCode;
        }
    }
    return 0x00;  // 默认：未知城市
}

// 根据坐标查找行政区
uint8_t sMPTTree::findDistrictByCoord(uint8_t cityCode, int32_t lat, int32_t lng) const {
    for (const auto& pair : districtMap) {
        const RegionInfo& info = pair.second;
        if (info.cityCode == cityCode &&
            lat >= info.minLat && lat <= info.maxLat &&
            lng >= info.minLng && lng <= info.maxLng) {
            return info.districtCode;
        }
    }
    return 0x00;  // 默认：未知行政区
}

// 获取网关的区域哈希 (后48bits = 后12个十六进制字符 = 12 nibbles)
uint64_t sMPTTree::getGatewayAreaHash(const std::string& gatewayId) const {
    // 网关 UUID 格式: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
    // 取后12个十六进制字符 (最后一段)
    std::string cleaned;
    for (char c : gatewayId) {
        if (c != '-') cleaned += c;
    }
    
    if (cleaned.length() >= 12) {
        std::string last12 = cleaned.substr(cleaned.length() - 12);
        return std::stoull(last12, nullptr, 16);
    }
    return 0;
}

// 获取数据格式代码
uint8_t sMPTTree::getDataFormatCode(const std::string& format) const {
    auto it = dataFormatMap.find(format);
    if (it != dataFormatMap.end()) {
        return it->second.formatCode;
    }
    return 0x01;  // 默认：BSM
}

// 计算 DOID 的 keccak 哈希前 36 bits (9 nibbles)
uint64_t sMPTTree::getDOIDIndex(const std::string& doid) const {
    // 将 DOID 转换为字节数组
    std::string hexStr = doid;
    if (hexStr.length() >= 2 && hexStr[0] == '0' && (hexStr[1] == 'x' || hexStr[1] == 'X')) {
        hexStr = hexStr.substr(2);
    }
    
    Bytes doidBytes;
    for (size_t i = 0; i + 1 < hexStr.length(); i += 2) {
        uint8_t byte = 0;
        char c1 = hexStr[i];
        char c2 = hexStr[i + 1];
        
        if (c1 >= '0' && c1 <= '9') byte = (c1 - '0') << 4;
        else if (c1 >= 'a' && c1 <= 'f') byte = (c1 - 'a' + 10) << 4;
        else if (c1 >= 'A' && c1 <= 'F') byte = (c1 - 'A' + 10) << 4;
        
        if (c2 >= '0' && c2 <= '9') byte |= (c2 - '0');
        else if (c2 >= 'a' && c2 <= 'f') byte |= (c2 - 'a' + 10);
        else if (c2 >= 'A' && c2 <= 'F') byte |= (c2 - 'A' + 10);
        
        doidBytes.push_back(byte);
    }
    
    // 计算 keccak256 哈希
    Hash256 hash = keccak256(doidBytes);
    
    // 取前 36 bits (前 5 字节的前 36 bits = 前 4.5 字节)
    // 即取前 5 字节然后只用前 36 bits
    uint64_t result = 0;
    result = (static_cast<uint64_t>(hash[0]) << 28) |
             (static_cast<uint64_t>(hash[1]) << 20) |
             (static_cast<uint64_t>(hash[2]) << 12) |
             (static_cast<uint64_t>(hash[3]) << 4) |
             (static_cast<uint64_t>(hash[4]) >> 4);
    return result & 0xFFFFFFFFFULL;  // 确保只有 36 bits
}

// 生成 36-nibble 复合键
// 格式: [2 城市哈希][2 行政区哈希][12 网关区域哈希][10 时间戳][1 数据格式][9 DO索引]
std::vector<uint8_t> sMPTTree::generateCompositeKey(const DOObject& obj) const {
    std::vector<uint8_t> key;
    key.reserve(36);
    
    // 计算坐标范围的中心点 (使用 int64_t 避免溢出)
    int64_t centerLat64 = (static_cast<int64_t>(obj.metaData.minLatitude) + 
                           static_cast<int64_t>(obj.metaData.maxLatitude)) / 2;
    int64_t centerLng64 = (static_cast<int64_t>(obj.metaData.minLongitude) + 
                           static_cast<int64_t>(obj.metaData.maxLongitude)) / 2;
    int32_t centerLat = static_cast<int32_t>(centerLat64);
    int32_t centerLng = static_cast<int32_t>(centerLng64);
    
    // 1. 城市哈希码 (2 nibbles)
    uint8_t cityCode = findCityByCoord(centerLat, centerLng);
    key.push_back((cityCode >> 4) & 0x0F);
    key.push_back(cityCode & 0x0F);
    
    // 2. 行政区哈希码 (2 nibbles)
    uint8_t districtCode = findDistrictByCoord(cityCode, centerLat, centerLng);
    key.push_back((districtCode >> 4) & 0x0F);
    key.push_back(districtCode & 0x0F);
    
    // 3. 网关区域哈希码 (12 nibbles = 48 bits)
    uint64_t gatewayHash = getGatewayAreaHash(obj.gatewayId);
    for (int i = 11; i >= 0; --i) {
        key.push_back((gatewayHash >> (i * 4)) & 0x0F);
    }
    
    // 4. 时间戳编码 (10 nibbles = 40 bits)
    // 使用 DO 时间窗口的结束时间
    time_t endTime = obj.metaData.endTime;
    for (int i = 9; i >= 0; --i) {
        key.push_back((endTime >> (i * 4)) & 0x0F);
    }
    
    // 5. 数据格式 (1 nibble)
    uint8_t formatCode = getDataFormatCode(obj.metaData.dataFormat);
    key.push_back(formatCode & 0x0F);
    
    // 6. DO 索引 (9 nibbles = 36 bits)
    uint64_t doIndex = getDOIDIndex(obj.doid);
    for (int i = 8; i >= 0; --i) {
        key.push_back((doIndex >> (i * 4)) & 0x0F);
    }
    
    return key;
}

// 查找共同前缀长度
size_t sMPTTree::commonPrefixLength(const std::vector<uint8_t>& a, 
                                     const std::vector<uint8_t>& b,
                                     size_t startA, size_t startB) {
    size_t len = 0;
    while (startA + len < a.size() && startB + len < b.size() && 
           a[startA + len] == b[startB + len]) {
        ++len;
    }
    return len;
}

// 插入节点
void sMPTTree::insert(sMPTNode*& node, const std::vector<uint8_t>& key, 
                       size_t depth, const Bytes& value) {
    if (!node) {
        node = new sMPTNode();
        node->type = sMPTNode::LEAF;
        node->path.assign(key.begin() + depth, key.end());
        node->value = value;
        nodeCount++;
        totalSize += sizeof(sMPTNode) + node->path.size() + value.size();
        return;
    }
    
    if (node->type == sMPTNode::LEAF) {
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
        
        sMPTNode* branch = new sMPTNode();
        branch->type = sMPTNode::BRANCH;
        nodeCount++;
        totalSize += sizeof(sMPTNode);
        
        Bytes oldValue = node->value;
        std::vector<uint8_t> oldPath = node->path;
        
        if (commonLen > 0) {
            node->type = sMPTNode::EXTENSION;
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
            sMPTNode* oldLeaf = new sMPTNode();
            oldLeaf->type = sMPTNode::LEAF;
            oldLeaf->path.assign(existingFullKey.begin() + depth + commonLen + 1, existingFullKey.end());
            oldLeaf->value = oldValue;
            branch->children[oldIndex] = oldLeaf;
            nodeCount++;
            totalSize += sizeof(sMPTNode) + oldLeaf->path.size() + oldValue.size();
        } else {
            branch->value = oldValue;
            totalSize += oldValue.size();
        }
        
        if (newIndex < 16) {
            sMPTNode* newLeaf = new sMPTNode();
            newLeaf->type = sMPTNode::LEAF;
            newLeaf->path.assign(key.begin() + depth + commonLen + 1, key.end());
            newLeaf->value = value;
            branch->children[newIndex] = newLeaf;
            nodeCount++;
            totalSize += sizeof(sMPTNode) + newLeaf->path.size() + value.size();
        } else {
            branch->value = value;
            totalSize += value.size();
        }
        
        return;
    }
    
    if (node->type == sMPTNode::EXTENSION) {
        size_t commonLen = commonPrefixLength(node->path, key, 0, depth);
        
        if (commonLen == node->path.size()) {
            insert(node->children[0], key, depth + commonLen, value);
            return;
        }
        
        sMPTNode* branch = new sMPTNode();
        branch->type = sMPTNode::BRANCH;
        nodeCount++;
        totalSize += sizeof(sMPTNode);
        
        if (commonLen < node->path.size()) {
            size_t extIndex = node->path[commonLen];
            if (commonLen + 1 < node->path.size()) {
                sMPTNode* newExt = new sMPTNode();
                newExt->type = sMPTNode::EXTENSION;
                newExt->path.assign(node->path.begin() + commonLen + 1, node->path.end());
                newExt->children[0] = node->children[0];
                branch->children[extIndex] = newExt;
                nodeCount++;
                totalSize += sizeof(sMPTNode) + newExt->path.size();
            } else {
                branch->children[extIndex] = node->children[0];
            }
        }
        
        size_t newIndex = (depth + commonLen < key.size()) ? key[depth + commonLen] : 16;
        if (newIndex < 16) {
            sMPTNode* newLeaf = new sMPTNode();
            newLeaf->type = sMPTNode::LEAF;
            newLeaf->path.assign(key.begin() + depth + commonLen + 1, key.end());
            newLeaf->value = value;
            branch->children[newIndex] = newLeaf;
            nodeCount++;
            totalSize += sizeof(sMPTNode) + newLeaf->path.size() + value.size();
        } else {
            branch->value = value;
            totalSize += value.size();
        }
        
        if (commonLen > 0) {
            node->path.resize(commonLen);
            node->children[0] = branch;
        } else {
            node->type = sMPTNode::BRANCH;
            node->path.clear();
            *node = *branch;
            delete branch;
            nodeCount--;
        }
        
        return;
    }
    
    if (node->type == sMPTNode::BRANCH) {
        if (depth >= key.size()) {
            totalSize -= node->value.size();
            node->value = value;
            totalSize += value.size();
            return;
        }
        
        uint8_t index = key[depth];
        insert(node->children[index], key, depth + 1, value);
    }
}

// 公共插入接口
void sMPTTree::insert(const DOObject& obj) {
    std::vector<uint8_t> key = generateCompositeKey(obj);
    Bytes value = obj.toRLP();
    insert(root, key, 0, value);
}

// 查找节点
bool sMPTTree::find(sMPTNode* node, const std::vector<uint8_t>& key, 
                     size_t depth, Bytes& outValue) const {
    if (!node) return false;
    
    if (node->type == sMPTNode::LEAF) {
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
    
    if (node->type == sMPTNode::EXTENSION) {
        if (depth + node->path.size() > key.size()) return false;
        
        for (size_t i = 0; i < node->path.size(); ++i) {
            if (key[depth + i] != node->path[i]) return false;
        }
        
        return find(node->children[0], key, depth + node->path.size(), outValue);
    }
    
    if (node->type == sMPTNode::BRANCH) {
        if (depth >= key.size()) {
            if (!node->value.empty()) {
                outValue = node->value;
                return true;
            }
            return false;
        }
        
        uint8_t index = key[depth];
        return find(node->children[index], key, depth + 1, outValue);
    }
    
    return false;
}

// 公共查找接口
bool sMPTTree::find(const DOObject& obj, Bytes& outValue) const {
    std::vector<uint8_t> key = generateCompositeKey(obj);
    return find(root, key, 0, outValue);
}

// 收集所有条目
void sMPTTree::collectAllEntries(sMPTNode* node, std::vector<uint8_t> prefix,
                                  std::vector<std::pair<std::vector<uint8_t>, Bytes>>& entries) const {
    if (!node) return;
    
    if (node->type == sMPTNode::LEAF) {
        std::vector<uint8_t> fullKey = prefix;
        fullKey.insert(fullKey.end(), node->path.begin(), node->path.end());
        entries.push_back({fullKey, node->value});
    } else if (node->type == sMPTNode::EXTENSION) {
        std::vector<uint8_t> newPrefix = prefix;
        newPrefix.insert(newPrefix.end(), node->path.begin(), node->path.end());
        collectAllEntries(node->children[0], newPrefix, entries);
    } else if (node->type == sMPTNode::BRANCH) {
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

// 收集指定前缀的条目
void sMPTTree::collectEntriesWithPrefix(sMPTNode* node, const std::vector<uint8_t>& targetPrefix,
                                        std::vector<uint8_t> currentPrefix,
                                        std::vector<std::pair<std::vector<uint8_t>, Bytes>>& entries) const {
    if (!node) return;
    
    size_t depth = currentPrefix.size();
    
    if (node->type == sMPTNode::LEAF) {
        std::vector<uint8_t> fullKey = currentPrefix;
        fullKey.insert(fullKey.end(), node->path.begin(), node->path.end());
        
        // 检查是否匹配目标前缀
        bool match = true;
        for (size_t i = 0; i < targetPrefix.size() && i < fullKey.size() && match; ++i) {
            if (fullKey[i] != targetPrefix[i]) match = false;
        }
        if (match && fullKey.size() >= targetPrefix.size()) {
            entries.push_back({fullKey, node->value});
        }
    } else if (node->type == sMPTNode::EXTENSION) {
        std::vector<uint8_t> newPrefix = currentPrefix;
        newPrefix.insert(newPrefix.end(), node->path.begin(), node->path.end());
        
        // 检查路径是否与目标前缀兼容
        bool compatible = true;
        for (size_t i = depth; i < newPrefix.size() && i < targetPrefix.size() && compatible; ++i) {
            if (newPrefix[i] != targetPrefix[i]) compatible = false;
        }
        if (compatible) {
            collectEntriesWithPrefix(node->children[0], targetPrefix, newPrefix, entries);
        }
    } else if (node->type == sMPTNode::BRANCH) {
        if (!node->value.empty() && currentPrefix.size() >= targetPrefix.size()) {
            bool match = true;
            for (size_t i = 0; i < targetPrefix.size() && match; ++i) {
                if (currentPrefix[i] != targetPrefix[i]) match = false;
            }
            if (match) {
                entries.push_back({currentPrefix, node->value});
            }
        }
        
        if (depth < targetPrefix.size()) {
            // 只遍历匹配的分支
            uint8_t targetChild = targetPrefix[depth];
            if (node->children[targetChild]) {
                std::vector<uint8_t> newPrefix = currentPrefix;
                newPrefix.push_back(targetChild);
                collectEntriesWithPrefix(node->children[targetChild], targetPrefix, newPrefix, entries);
            }
        } else {
            // 已经匹配了目标前缀，收集所有子条目
            for (int i = 0; i < 16; ++i) {
                if (node->children[i]) {
                    std::vector<uint8_t> newPrefix = currentPrefix;
                    newPrefix.push_back(i);
                    collectAllEntries(node->children[i], newPrefix, entries);
                }
            }
        }
    }
}

// 按城市查询
std::vector<DOObject> sMPTTree::queryByCity(uint8_t cityCode) const {
    std::vector<DOObject> results;
    
    // 构建城市前缀 (2 nibbles)
    std::vector<uint8_t> prefix;
    prefix.push_back((cityCode >> 4) & 0x0F);
    prefix.push_back(cityCode & 0x0F);
    
    std::vector<std::pair<std::vector<uint8_t>, Bytes>> entries;
    collectEntriesWithPrefix(root, prefix, {}, entries);
    
    for (const auto& entry : entries) {
        DOObject obj = DOObject::fromRLP(entry.second);
        if (!obj.doid.empty()) {
            results.push_back(obj);
        }
    }
    
    return results;
}

// 按行政区查询
std::vector<DOObject> sMPTTree::queryByDistrict(uint8_t cityCode, uint8_t districtCode) const {
    std::vector<DOObject> results;
    
    // 构建城市+行政区前缀 (4 nibbles)
    std::vector<uint8_t> prefix;
    prefix.push_back((cityCode >> 4) & 0x0F);
    prefix.push_back(cityCode & 0x0F);
    prefix.push_back((districtCode >> 4) & 0x0F);
    prefix.push_back(districtCode & 0x0F);
    
    std::vector<std::pair<std::vector<uint8_t>, Bytes>> entries;
    collectEntriesWithPrefix(root, prefix, {}, entries);
    
    for (const auto& entry : entries) {
        DOObject obj = DOObject::fromRLP(entry.second);
        if (!obj.doid.empty()) {
            results.push_back(obj);
        }
    }
    
    return results;
}

// 区域范围查询
std::vector<DOObject> sMPTTree::rangeQuery(time_t startTimeMin, time_t startTimeMax,
                                            time_t endTimeMin, time_t endTimeMax,
                                            int32_t minLat, int32_t maxLat,
                                            int32_t minLng, int32_t maxLng) const {
    std::vector<DOObject> results;
    
    // 收集所有条目并过滤
    std::vector<std::pair<std::vector<uint8_t>, Bytes>> entries;
    collectAllEntries(root, {}, entries);
    
    for (const auto& entry : entries) {
        DOObject obj = DOObject::fromRLP(entry.second);
        if (!obj.doid.empty()) {
            int32_t centerLat = (obj.metaData.minLatitude + obj.metaData.maxLatitude) / 2;
            int32_t centerLng = (obj.metaData.minLongitude + obj.metaData.maxLongitude) / 2;
            
            bool inTimeRange = obj.metaData.endTime >= endTimeMin && obj.metaData.endTime <= endTimeMax;
            bool inSpaceRange = centerLat >= minLat && centerLat <= maxLat &&
                               centerLng >= minLng && centerLng <= maxLng;
            
            if (inTimeRange && inSpaceRange) {
                results.push_back(obj);
            }
        }
    }
    
    return results;
}

// 删除节点
void sMPTTree::deleteNode(sMPTNode* node) {
    if (!node) return;
    
    for (int i = 0; i < 16; ++i) {
        deleteNode(node->children[i]);
    }
    
    delete node;
}

// 计算节点哈希
Hash256 sMPTTree::computeNodeHash(sMPTNode* node) const {
    if (!node) {
        Hash256 emptyHash;
        emptyHash.fill(0);
        return emptyHash;
    }
    
    Bytes data;
    
    if (node->type == sMPTNode::LEAF) {
        data.push_back(0x00);
        data.insert(data.end(), node->path.begin(), node->path.end());
        data.insert(data.end(), node->value.begin(), node->value.end());
    } else if (node->type == sMPTNode::EXTENSION) {
        data.push_back(0x01);
        data.insert(data.end(), node->path.begin(), node->path.end());
        Hash256 childHash = computeNodeHash(node->children[0]);
        data.insert(data.end(), childHash.begin(), childHash.end());
    } else if (node->type == sMPTNode::BRANCH) {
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

Hash256 sMPTTree::getRootHash() const {
    return computeNodeHash(root);
}

size_t sMPTTree::getNodeCount() const {
    return nodeCount;
}

size_t sMPTTree::getTotalSize() const {
    return totalSize;
}

void sMPTTree::clear() {
    deleteNode(root);
    root = nullptr;
    nodeCount = 0;
    totalSize = 0;
}

void sMPTTree::printTree() const {
    std::cout << "sMPT Tree (36-nibble key):" << std::endl;
    std::cout << "  Key format: [2 city][2 district][12 gateway][10 timestamp][1 format][9 DO_index]" << std::endl;
    std::cout << "  Node count: " << nodeCount << std::endl;
    std::cout << "  Total size: " << totalSize << " bytes" << std::endl;
    
    Hash256 rootHash = getRootHash();
    std::cout << "  Root hash: " << bytesToHex(rootHash) << std::endl;
}

void sMPTTree::printHashMaps() const {
    std::cout << "\n===== sMPT 哈希映射表 =====" << std::endl;
    
    std::cout << "\n城市映射 (" << cityMap.size() << " 个):" << std::endl;
    for (const auto& pair : cityMap) {
        std::cout << "  " << pair.first << " -> 0x" 
                  << std::hex << std::setfill('0') << std::setw(2) << (int)pair.second.cityCode 
                  << std::dec << std::endl;
    }
    
    std::cout << "\n数据格式映射 (" << dataFormatMap.size() << " 个):" << std::endl;
    for (const auto& pair : dataFormatMap) {
        std::cout << "  " << pair.first << " -> 0x" 
                  << std::hex << (int)pair.second.formatCode << std::dec << std::endl;
    }
    
    std::cout << "\n网关数量: " << gatewayMap.size() << std::endl;
}

} // namespace merkle
