#include "do_object.h"
#include "rlp_encoder.h"
#include "utils.h"
#include <iostream>
#include <sstream>
#include <iomanip>

namespace merkle {

DOObject::DOObject() : timestamp(0) {}

// 将十六进制字符串转换为字节数组 (本地版本，避免与utils.h冲突)
static Bytes localHexToBytes(const std::string& hex) {
    Bytes bytes;
    std::string hexStr = hex;
    
    // 移除 0x 前缀
    if (hexStr.length() >= 2 && hexStr[0] == '0' && (hexStr[1] == 'x' || hexStr[1] == 'X')) {
        hexStr = hexStr.substr(2);
    }
    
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
        
        bytes.push_back(byte);
    }
    
    return bytes;
}

Bytes DOObject::getDOIDBytes() const {
    return localHexToBytes(doid);
}

Hash256 DOObject::getDOIDHash() const {
    Bytes bytes = getDOIDBytes();
    Hash256 hash;
    
    if (bytes.size() >= 32) {
        std::copy(bytes.begin(), bytes.begin() + 32, hash.begin());
    } else {
        std::fill(hash.begin(), hash.end(), 0);
        std::copy(bytes.begin(), bytes.end(), hash.begin());
    }
    
    return hash;
}

Hash256 DOObject::getDOHash() const {
    Bytes data = toRLP();
    return sha256(data);
}

Bytes DOObject::toRLP() const {
    // 编码所有字段到一个列表
    std::vector<Bytes> items;
    
    // doid
    items.push_back(RLPEncoder::encode(doid));
    
    // gatewayId
    items.push_back(RLPEncoder::encode(gatewayId));
    
    // timestamp
    items.push_back(RLPEncoder::encode(static_cast<uint64_t>(timestamp)));
    
    // MetaData 作为子列表
    std::vector<Bytes> metaItems;
    metaItems.push_back(RLPEncoder::encode(metaData.manufacturer));
    metaItems.push_back(RLPEncoder::encode(metaData.dataNum));
    metaItems.push_back(RLPEncoder::encode(metaData.dataFormat));
    metaItems.push_back(RLPEncoder::encode(static_cast<uint64_t>(metaData.startTime)));
    metaItems.push_back(RLPEncoder::encode(static_cast<uint64_t>(metaData.endTime)));
    metaItems.push_back(RLPEncoder::encode(static_cast<uint64_t>(metaData.minLatitude + 900000000)));
    metaItems.push_back(RLPEncoder::encode(static_cast<uint64_t>(metaData.maxLatitude + 900000000)));
    metaItems.push_back(RLPEncoder::encode(static_cast<uint64_t>(metaData.minLongitude + 1800000000)));
    metaItems.push_back(RLPEncoder::encode(static_cast<uint64_t>(metaData.maxLongitude + 1800000000)));
    items.push_back(RLPEncoder::encodeList(metaItems));
    
    // offChainPath
    items.push_back(RLPEncoder::encode(offChainPath));
    
    // dataHash
    items.push_back(RLPEncoder::encode(dataHash));
    
    // gatewaySig
    items.push_back(RLPEncoder::encode(gatewaySig));
    
    return RLPEncoder::encodeList(items);
}

DOObject DOObject::fromRLP(const Bytes& data) {
    DOObject obj;
    
    if (data.empty()) return obj;
    
    try {
        std::vector<Bytes> items = RLPDecoder::decodeList(data);
        
        if (items.size() < 7) return obj;
        
        // doid
        obj.doid = RLPDecoder::decodeString(items[0]);
        
        // gatewayId
        obj.gatewayId = RLPDecoder::decodeString(items[1]);
        
        // timestamp
        obj.timestamp = static_cast<time_t>(RLPDecoder::decodeUint64(items[2]));
        
        // MetaData
        std::vector<Bytes> metaItems = RLPDecoder::decodeList(items[3]);
        if (metaItems.size() >= 9) {
            obj.metaData.manufacturer = RLPDecoder::decodeString(metaItems[0]);
            obj.metaData.dataNum = static_cast<uint32_t>(RLPDecoder::decodeUint64(metaItems[1]));
            obj.metaData.dataFormat = RLPDecoder::decodeString(metaItems[2]);
            obj.metaData.startTime = static_cast<time_t>(RLPDecoder::decodeUint64(metaItems[3]));
            obj.metaData.endTime = static_cast<time_t>(RLPDecoder::decodeUint64(metaItems[4]));
            obj.metaData.minLatitude = static_cast<int32_t>(RLPDecoder::decodeUint64(metaItems[5])) - 900000000;
            obj.metaData.maxLatitude = static_cast<int32_t>(RLPDecoder::decodeUint64(metaItems[6])) - 900000000;
            obj.metaData.minLongitude = static_cast<int32_t>(RLPDecoder::decodeUint64(metaItems[7])) - 1800000000;
            obj.metaData.maxLongitude = static_cast<int32_t>(RLPDecoder::decodeUint64(metaItems[8])) - 1800000000;
        }
        
        // offChainPath
        obj.offChainPath = RLPDecoder::decodeString(items[4]);
        
        // dataHash
        obj.dataHash = RLPDecoder::decodeString(items[5]);
        
        // gatewaySig
        obj.gatewaySig = RLPDecoder::decodeString(items[6]);
        
    } catch (const std::exception& e) {
        std::cerr << "Error decoding RLP: " << e.what() << std::endl;
    }
    
    return obj;
}

void DOObject::print() const {
    std::cout << "DOObject:" << std::endl;
    std::cout << "  DOID: " << doid << std::endl;
    std::cout << "  GatewayID: " << gatewayId << std::endl;
    std::cout << "  Timestamp: " << timestamp << std::endl;
    std::cout << "  MetaData:" << std::endl;
    std::cout << "    Manufacturer: " << metaData.manufacturer << std::endl;
    std::cout << "    DataNum: " << metaData.dataNum << std::endl;
    std::cout << "    DataFormat: " << metaData.dataFormat << std::endl;
    std::cout << "    StartTime: " << metaData.startTime << std::endl;
    std::cout << "    EndTime: " << metaData.endTime << std::endl;
    std::cout << "    Latitude: [" << (metaData.minLatitude / 10000000.0) << "°, " 
              << (metaData.maxLatitude / 10000000.0) << "°]" << std::endl;
    std::cout << "    Longitude: [" << (metaData.minLongitude / 10000000.0) << "°, " 
              << (metaData.maxLongitude / 10000000.0) << "°]" << std::endl;
    std::cout << "  OffChainPath: " << offChainPath << std::endl;
    std::cout << "  DataHash: " << dataHash << std::endl;
    std::cout << "  GatewaySig: " << gatewaySig.substr(0, 20) << "..." << std::endl;
}

} // namespace merkle
