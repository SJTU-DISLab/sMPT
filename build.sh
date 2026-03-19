#!/bin/bash
# 三种 Merkle 树结构测试程序构建脚本
# Ubuntu 22.04 x86_64 环境

set -e

echo "======================================"
echo "安装依赖..."
echo "======================================"

# 更新包列表
sudo apt-get update

# 安装编译工具
sudo apt-get install -y build-essential cmake

# 安装 OpenSSL 开发库 (用于 SHA256)
sudo apt-get install -y libssl-dev

echo ""
echo "======================================"
echo "创建构建目录..."
echo "======================================"

cd "$(dirname "$0")"
mkdir -p build
cd build

echo ""
echo "======================================"
echo "配置 CMake..."
echo "======================================"

cmake ..

echo ""
echo "======================================"
echo "编译..."
echo "======================================"

make -j$(nproc)

echo ""
echo "======================================"
echo "编译完成！"
echo "======================================"

echo ""
echo "可执行文件位置: $(pwd)/tree_comparison"
echo ""
echo "使用方法:"
echo "  ./tree_comparison <csv_file> [query_count]"
echo ""
echo "示例:"
echo "  ./tree_comparison ../../fisco/V2x/BSMTest.csv"
echo "  ./tree_comparison ../../fisco/V2x/BSMTest.csv 500"
echo ""
