#!/bin/bash
# 运行测试脚本

set -e

cd "$(dirname "$0")"

# 检查是否已编译
if [ ! -f "build/tree_comparison" ]; then
    echo "可执行文件不存在，先运行编译..."
    ./build.sh
fi

echo "======================================"
echo "运行三种 Merkle 树对比测试"
echo "======================================"

# 检查 CSV 文件参数
CSV_FILE="${1:-../fisco/V2x/BSMTest.csv}"
QUERY_COUNT="${2:-100}"

if [ ! -f "$CSV_FILE" ]; then
    echo "错误: CSV 文件不存在: $CSV_FILE"
    echo ""
    echo "用法: $0 [csv_file] [query_count]"
    echo "示例: $0 ../fisco/V2x/BSMTest.csv 100"
    exit 1
fi

echo "CSV 文件: $CSV_FILE"
echo "查询次数: $QUERY_COUNT"
echo ""

# 运行测试
./build/tree_comparison "$CSV_FILE" "$QUERY_COUNT"
