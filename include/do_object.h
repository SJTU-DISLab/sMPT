#ifndef DO_OBJECT_H
#define DO_OBJECT_H

#include "types.h"
#include <string>
#include <ctime>

namespace merkle {

// MetaData 结构
struct MetaData {
    std::string manufacturer;     // 厂商
    uint32_t dataNum;             // 数据条数
    std::string dataFormat;       // 数据格式 (如 "BSM")
    time_t startTime;             // 开始时间
    time_t endTime;               // 结束时间
    int32_t minLatitude;          // 最小纬度 (1e-7 度)
    int32_t maxLatitude;          // 最大纬度 (1e-7 度)
    int32_t minLongitude;         // 最小经度 (1e-7 度)
    int32_t maxLongitude;         // 最大经度 (1e-7 度)
    
    MetaData() : dataNum(0), startTime(0), endTime(0),
                 minLatitude(0), maxLatitude(0), minLongitude(0), maxLongitude(0) {}
};

// DO 数据对象 - 聚合数据
class DOObject {
public:
    std::string doid;             // DO标识 (0x + 64 hex chars = 256-bit)
    std::string gatewayId;        // 网关标识 (UUID格式)
    time_t timestamp;             // 时间戳
    MetaData metaData;            // 元数据
    std::string offChainPath;     // 链下存储路径
    std::string dataHash;         // 数据哈希 (0x + 64 hex chars)
    std::string gatewaySig;       // 网关签名
    
    DOObject();
    
    // 获取 DOID 的字节表示
    Bytes getDOIDBytes() const;
    
    // 获取 DOID 的哈希值 (256-bit)
    Hash256 getDOIDHash() const;
    
    // 获取 DO 哈希 (用于索引)
    Hash256 getDOHash() const;
    
    // 序列化为 RLP
    Bytes toRLP() const;
    
    // 从 RLP 反序列化 (静态方法)
    static DOObject fromRLP(const Bytes& data);
    
    // 打印对象信息
    void print() const;
};

} // namespace merkle

#endif // DO_OBJECT_H
