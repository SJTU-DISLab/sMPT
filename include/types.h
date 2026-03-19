#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <array>
#include <memory>

namespace merkle {

// 基本类型定义
using Byte = uint8_t;
using Bytes = std::vector<Byte>;
using Hash256 = std::array<Byte, 32>;  // 256-bit hash
using Hash160 = std::array<Byte, 20>;  // 160-bit address
using Address160 = std::array<Byte, 20>;  // 以太坊地址 (160-bit)
using Nibbles = std::vector<uint8_t>;  // 半字节序列

// 常量定义
constexpr size_t ADDRESS_BYTES = 20;        // 以太坊地址长度 160 bits
constexpr size_t STORAGE_KEY_BYTES = 32;    // 存储键长度 256 bits
constexpr size_t SMPT_KEY_NIBBLES = 36;     // sMPT 键长度 36 nibbles
constexpr size_t TIME_WINDOW_SECONDS = 1800; // 30分钟时间窗口

// Position3D 结构
struct Position3D {
    int32_t latitude;   // 纬度 (1e-7 度)
    int32_t longitude;  // 经度 (1e-7 度)
    int32_t elevation;  // 海拔
};

// 辅助函数声明
Bytes hexToBytes(const std::string& hex);
std::string bytesToHex(const Bytes& bytes);
std::string bytesToHex(const Hash256& hash);
Hash256 sha256(const Bytes& data);
Hash256 keccak256(const Bytes& data);

} // namespace merkle
