#include "rlp_encoder.h"
#include <cstring>

namespace merkle {

// RLP 编码常量
constexpr uint8_t RLP_SHORT_STRING_BASE = 0x80;
constexpr uint8_t RLP_LONG_STRING_BASE = 0xB7;
constexpr uint8_t RLP_SHORT_LIST_BASE = 0xC0;
constexpr uint8_t RLP_LONG_LIST_BASE = 0xF7;

Bytes RLPEncoder::toBigEndian(uint64_t value) {
    Bytes result;
    if (value == 0) {
        return result;
    }
    
    while (value > 0) {
        result.insert(result.begin(), static_cast<Byte>(value & 0xFF));
        value >>= 8;
    }
    return result;
}

Bytes RLPEncoder::encodeLength(size_t len, uint8_t offset) {
    Bytes result;
    
    if (len < 56) {
        result.push_back(static_cast<Byte>(offset + len));
    } else {
        Bytes lenBytes = toBigEndian(len);
        result.push_back(static_cast<Byte>(offset + 55 + lenBytes.size()));
        result.insert(result.end(), lenBytes.begin(), lenBytes.end());
    }
    
    return result;
}

Bytes RLPEncoder::encode(uint8_t value) {
    if (value == 0) {
        return {RLP_SHORT_STRING_BASE};
    } else if (value < RLP_SHORT_STRING_BASE) {
        return {value};
    } else {
        return {RLP_SHORT_STRING_BASE + 1, value};
    }
}

Bytes RLPEncoder::encode(uint16_t value) {
    return encode(static_cast<uint64_t>(value));
}

Bytes RLPEncoder::encode(uint32_t value) {
    return encode(static_cast<uint64_t>(value));
}

Bytes RLPEncoder::encode(int16_t value) {
    return encode(static_cast<int64_t>(value));
}

Bytes RLPEncoder::encode(int32_t value) {
    return encode(static_cast<int64_t>(value));
}

Bytes RLPEncoder::encode(uint64_t value) {
    if (value == 0) {
        return {RLP_SHORT_STRING_BASE};  // 空字符串表示 0
    } else if (value < RLP_SHORT_STRING_BASE) {
        return {static_cast<Byte>(value)};
    } else {
        Bytes valueBytes = toBigEndian(value);
        Bytes result = encodeLength(valueBytes.size(), RLP_SHORT_STRING_BASE);
        result.insert(result.end(), valueBytes.begin(), valueBytes.end());
        return result;
    }
}

Bytes RLPEncoder::encode(int64_t value) {
    // 对于负数，使用补码表示
    if (value >= 0) {
        return encode(static_cast<uint64_t>(value));
    } else {
        // 负数需要特殊处理
        Bytes valueBytes;
        int64_t v = value;
        for (int i = 0; i < 8; ++i) {
            valueBytes.insert(valueBytes.begin(), static_cast<Byte>(v & 0xFF));
            v >>= 8;
        }
        // 去除前导 0xFF (如果不影响符号位)
        while (valueBytes.size() > 1 && valueBytes[0] == 0xFF && (valueBytes[1] & 0x80)) {
            valueBytes.erase(valueBytes.begin());
        }
        
        Bytes result = encodeLength(valueBytes.size(), RLP_SHORT_STRING_BASE);
        result.insert(result.end(), valueBytes.begin(), valueBytes.end());
        return result;
    }
}

Bytes RLPEncoder::encode(bool value) {
    return encode(value ? static_cast<uint8_t>(1) : static_cast<uint8_t>(0));
}

Bytes RLPEncoder::encode(const Bytes& data) {
    if (data.size() == 1 && data[0] < RLP_SHORT_STRING_BASE) {
        return data;
    }
    
    Bytes result = encodeLength(data.size(), RLP_SHORT_STRING_BASE);
    result.insert(result.end(), data.begin(), data.end());
    return result;
}

Bytes RLPEncoder::encode(const std::string& str) {
    Bytes data(str.begin(), str.end());
    return encode(data);
}

Bytes RLPEncoder::encode(const Hash256& hash) {
    Bytes data(hash.begin(), hash.end());
    return encode(data);
}

Bytes RLPEncoder::encode(const Hash160& hash) {
    Bytes data(hash.begin(), hash.end());
    return encode(data);
}

Bytes RLPEncoder::encodeList(const std::vector<Bytes>& items) {
    Bytes payload;
    for (const auto& item : items) {
        payload.insert(payload.end(), item.begin(), item.end());
    }
    
    Bytes result = encodeLength(payload.size(), RLP_SHORT_LIST_BASE);
    result.insert(result.end(), payload.begin(), payload.end());
    return result;
}

Bytes RLPEncoder::encodeEmpty() {
    return {RLP_SHORT_STRING_BASE};
}

// RLP Decoder

RLPDecoder::DecodedItem RLPDecoder::decode(const Bytes& data, size_t offset) {
    DecodedItem result;
    
    if (offset >= data.size()) {
        result.consumed = 0;
        result.isList = false;
        return result;
    }
    
    uint8_t prefix = data[offset];
    
    if (prefix < RLP_SHORT_STRING_BASE) {
        // 单字节值
        result.data = {prefix};
        result.consumed = 1;
        result.isList = false;
    } else if (prefix <= RLP_LONG_STRING_BASE) {
        // 短字符串 (0-55 字节)
        size_t len = prefix - RLP_SHORT_STRING_BASE;
        result.data = Bytes(data.begin() + offset + 1, data.begin() + offset + 1 + len);
        result.consumed = 1 + len;
        result.isList = false;
    } else if (prefix < RLP_SHORT_LIST_BASE) {
        // 长字符串
        size_t lenBytes = prefix - RLP_LONG_STRING_BASE;
        size_t len = 0;
        for (size_t i = 0; i < lenBytes; ++i) {
            len = (len << 8) | data[offset + 1 + i];
        }
        result.data = Bytes(data.begin() + offset + 1 + lenBytes,
                           data.begin() + offset + 1 + lenBytes + len);
        result.consumed = 1 + lenBytes + len;
        result.isList = false;
    } else if (prefix <= RLP_LONG_LIST_BASE) {
        // 短列表 (总长度 0-55 字节)
        size_t len = prefix - RLP_SHORT_LIST_BASE;
        result.data = Bytes(data.begin() + offset + 1, data.begin() + offset + 1 + len);
        result.consumed = 1 + len;
        result.isList = true;
    } else {
        // 长列表
        size_t lenBytes = prefix - RLP_LONG_LIST_BASE;
        size_t len = 0;
        for (size_t i = 0; i < lenBytes; ++i) {
            len = (len << 8) | data[offset + 1 + i];
        }
        result.data = Bytes(data.begin() + offset + 1 + lenBytes,
                           data.begin() + offset + 1 + lenBytes + len);
        result.consumed = 1 + lenBytes + len;
        result.isList = true;
    }
    
    return result;
}

std::vector<Bytes> RLPDecoder::decodeList(const Bytes& data) {
    std::vector<Bytes> items;
    
    if (data.empty()) return items;
    
    // 首先解码外层列表
    auto decoded = decode(data, 0);
    if (!decoded.isList) {
        return items;  // 不是列表
    }
    
    // 遍历列表内容
    size_t offset = 0;
    while (offset < decoded.data.size()) {
        auto item = decode(decoded.data, offset);
        if (item.consumed == 0) break;
        items.push_back(item.data);
        offset += item.consumed;
    }
    
    return items;
}

uint64_t RLPDecoder::decodeUint64(const Bytes& data) {
    uint64_t value = 0;
    for (const auto& b : data) {
        value = (value << 8) | b;
    }
    return value;
}

int64_t RLPDecoder::decodeInt64(const Bytes& data) {
    if (data.empty()) return 0;
    
    // 检查符号位
    if (data[0] & 0x80) {
        // 负数
        int64_t value = -1;  // 全 1
        for (const auto& b : data) {
            value = (value << 8) | b;
        }
        return value;
    } else {
        return static_cast<int64_t>(decodeUint64(data));
    }
}

std::string RLPDecoder::decodeString(const Bytes& data) {
    return std::string(data.begin(), data.end());
}

bool RLPDecoder::decodeBool(const Bytes& data) {
    return !data.empty() && data[0] != 0;
}

} // namespace merkle
