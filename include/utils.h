#pragma once

#include "types.h"
#include <string>
#include <chrono>
#include <functional>

namespace merkle {

/**
 * 十六进制字符串转字节数组
 */
Bytes hexToBytes(const std::string& hex);

/**
 * 字节数组转十六进制字符串
 */
std::string bytesToHex(const Bytes& bytes);
std::string bytesToHex(const Hash256& hash);
std::string bytesToHex(const Hash160& hash);

/**
 * SHA256 哈希
 */
Hash256 sha256(const Bytes& data);

/**
 * Keccak256 哈希 (以太坊使用)
 */
Hash256 keccak256(const Bytes& data);

/**
 * 将字节数组转换为 nibbles
 */
Nibbles bytesToNibbles(const Bytes& bytes);
Nibbles bytesToNibbles(const Hash256& hash);
Nibbles bytesToNibbles(const Hash160& hash);

/**
 * 将 nibbles 转换为字节数组
 */
Bytes nibblesToBytes(const Nibbles& nibbles);

/**
 * 计算共同前缀长度
 */
size_t commonPrefixLength(const Nibbles& a, const Nibbles& b, size_t startA = 0, size_t startB = 0);

/**
 * HP (Hex-Prefix) 编码
 * 用于 MPT 中对 nibbles 进行编码
 * @param nibbles 要编码的 nibbles
 * @param isLeaf 是否是叶子节点
 */
Bytes hpEncode(const Nibbles& nibbles, bool isLeaf);

/**
 * HP 解码
 */
std::pair<Nibbles, bool> hpDecode(const Bytes& encoded);

/**
 * 性能计时器
 */
class Timer {
public:
    Timer() : start_(std::chrono::high_resolution_clock::now()) {}
    
    void reset() {
        start_ = std::chrono::high_resolution_clock::now();
    }
    
    double elapsedMs() const {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::milli>(end - start_).count();
    }
    
    double elapsedUs() const {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::micro>(end - start_).count();
    }
    
private:
    std::chrono::high_resolution_clock::time_point start_;
};

/**
 * 内存大小格式化
 */
std::string formatBytes(size_t bytes);

/**
 * 打印分隔线
 */
void printSeparator(char c = '=', int width = 60);

/**
 * 打印标题
 */
void printTitle(const std::string& title);

} // namespace merkle
