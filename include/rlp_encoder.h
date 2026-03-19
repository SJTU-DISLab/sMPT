#pragma once

#include "types.h"
#include <vector>
#include <string>

namespace merkle {

/**
 * RLP (Recursive Length Prefix) 编码器
 * 以太坊使用的序列化格式
 */
class RLPEncoder {
public:
    // 编码单个字节
    static Bytes encode(uint8_t value);
    
    // 编码整数
    static Bytes encode(uint16_t value);
    static Bytes encode(uint32_t value);
    static Bytes encode(int16_t value);
    static Bytes encode(int32_t value);
    static Bytes encode(uint64_t value);
    static Bytes encode(int64_t value);
    
    // 编码布尔值
    static Bytes encode(bool value);
    
    // 编码字节数组
    static Bytes encode(const Bytes& data);
    
    // 编码字符串
    static Bytes encode(const std::string& str);
    
    // 编码哈希
    static Bytes encode(const Hash256& hash);
    static Bytes encode(const Hash160& hash);
    
    // 编码列表 (将多个 RLP 编码的元素组合成列表)
    static Bytes encodeList(const std::vector<Bytes>& items);
    
    // 空值编码
    static Bytes encodeEmpty();
    
private:
    // 编码长度前缀
    static Bytes encodeLength(size_t len, uint8_t offset);
    
    // 将整数转换为大端字节数组
    static Bytes toBigEndian(uint64_t value);
};

/**
 * RLP 解码器
 */
class RLPDecoder {
public:
    struct DecodedItem {
        Bytes data;
        size_t consumed;
        bool isList;
    };
    
    // 解码单个项
    static DecodedItem decode(const Bytes& data, size_t offset = 0);
    
    // 解码列表
    static std::vector<Bytes> decodeList(const Bytes& data);
    
    // 解码为基本类型
    static uint64_t decodeUint64(const Bytes& data);
    static int64_t decodeInt64(const Bytes& data);
    static std::string decodeString(const Bytes& data);
    static bool decodeBool(const Bytes& data);
};

} // namespace merkle
