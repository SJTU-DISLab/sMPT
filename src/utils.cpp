#include "utils.h"
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <cstring>

namespace merkle {

Bytes hexToBytes(const std::string& hex) {
    Bytes bytes;
    bytes.reserve(hex.length() / 2);
    
    for (size_t i = 0; i < hex.length(); i += 2) {
        std::string byteStr = hex.substr(i, 2);
        bytes.push_back(static_cast<Byte>(std::stoi(byteStr, nullptr, 16)));
    }
    
    return bytes;
}

std::string bytesToHex(const Bytes& bytes) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (const auto& b : bytes) {
        ss << std::setw(2) << static_cast<int>(b);
    }
    return ss.str();
}

std::string bytesToHex(const Hash256& hash) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (const auto& b : hash) {
        ss << std::setw(2) << static_cast<int>(b);
    }
    return ss.str();
}

std::string bytesToHex(const Hash160& hash) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (const auto& b : hash) {
        ss << std::setw(2) << static_cast<int>(b);
    }
    return ss.str();
}

Hash256 sha256(const Bytes& data) {
    Hash256 hash;
    SHA256(data.data(), data.size(), hash.data());
    return hash;
}

// 简化的 Keccak256 实现 (使用 OpenSSL 3.x 的 EVP 接口)
// 注意：这里使用 SHA3-256 代替 Keccak-256，实际以太坊使用的是 Keccak-256
// 为简化实现，这里使用 SHA256 作为替代
Hash256 keccak256(const Bytes& data) {
    Hash256 hash;
    // 在实际实现中应使用 Keccak-256
    // 这里使用 SHA256 作为简化替代
    SHA256(data.data(), data.size(), hash.data());
    return hash;
}

Nibbles bytesToNibbles(const Bytes& bytes) {
    Nibbles nibbles;
    nibbles.reserve(bytes.size() * 2);
    for (const auto& b : bytes) {
        nibbles.push_back((b >> 4) & 0x0F);
        nibbles.push_back(b & 0x0F);
    }
    return nibbles;
}

Nibbles bytesToNibbles(const Hash256& hash) {
    Nibbles nibbles;
    nibbles.reserve(64);
    for (const auto& b : hash) {
        nibbles.push_back((b >> 4) & 0x0F);
        nibbles.push_back(b & 0x0F);
    }
    return nibbles;
}

Nibbles bytesToNibbles(const Hash160& hash) {
    Nibbles nibbles;
    nibbles.reserve(40);
    for (const auto& b : hash) {
        nibbles.push_back((b >> 4) & 0x0F);
        nibbles.push_back(b & 0x0F);
    }
    return nibbles;
}

Bytes nibblesToBytes(const Nibbles& nibbles) {
    Bytes bytes;
    bytes.reserve((nibbles.size() + 1) / 2);
    
    for (size_t i = 0; i < nibbles.size(); i += 2) {
        uint8_t high = nibbles[i];
        uint8_t low = (i + 1 < nibbles.size()) ? nibbles[i + 1] : 0;
        bytes.push_back((high << 4) | low);
    }
    
    return bytes;
}

size_t commonPrefixLength(const Nibbles& a, const Nibbles& b, size_t startA, size_t startB) {
    size_t len = 0;
    size_t maxLen = std::min(a.size() - startA, b.size() - startB);
    
    while (len < maxLen && a[startA + len] == b[startB + len]) {
        ++len;
    }
    
    return len;
}

Bytes hpEncode(const Nibbles& nibbles, bool isLeaf) {
    Bytes encoded;
    
    // 计算标志字节
    uint8_t flag = isLeaf ? 0x20 : 0x00;
    bool oddLength = (nibbles.size() % 2) == 1;
    
    if (oddLength) {
        // 奇数个 nibbles：标志 + 第一个 nibble 组成第一个字节
        flag |= 0x10;
        encoded.push_back(flag | nibbles[0]);
        
        // 剩余 nibbles 两两组合
        for (size_t i = 1; i < nibbles.size(); i += 2) {
            encoded.push_back((nibbles[i] << 4) | nibbles[i + 1]);
        }
    } else {
        // 偶数个 nibbles：标志单独占一个字节的高 4 位
        encoded.push_back(flag);
        
        // nibbles 两两组合
        for (size_t i = 0; i < nibbles.size(); i += 2) {
            encoded.push_back((nibbles[i] << 4) | nibbles[i + 1]);
        }
    }
    
    return encoded;
}

std::pair<Nibbles, bool> hpDecode(const Bytes& encoded) {
    if (encoded.empty()) {
        return {{}, false};
    }
    
    Nibbles nibbles;
    uint8_t flag = encoded[0];
    bool isLeaf = (flag & 0x20) != 0;
    bool oddLength = (flag & 0x10) != 0;
    
    if (oddLength) {
        // 第一个字节的低 4 位是第一个 nibble
        nibbles.push_back(flag & 0x0F);
    }
    
    // 解码剩余字节
    for (size_t i = 1; i < encoded.size(); ++i) {
        nibbles.push_back((encoded[i] >> 4) & 0x0F);
        nibbles.push_back(encoded[i] & 0x0F);
    }
    
    return {nibbles, isLeaf};
}

std::string formatBytes(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unitIndex = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && unitIndex < 4) {
        size /= 1024.0;
        ++unitIndex;
    }
    
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << size << " " << units[unitIndex];
    return ss.str();
}

void printSeparator(char c, int width) {
    std::cout << std::string(width, c) << std::endl;
}

void printTitle(const std::string& title) {
    printSeparator('=', 60);
    std::cout << "  " << title << std::endl;
    printSeparator('=', 60);
}

} // namespace merkle
