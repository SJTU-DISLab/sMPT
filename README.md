# 三种 Merkle 树结构性能对比测试

## 项目概述

本项目实现并对比了三种不同的 Merkle 树结构，用于存储和查询车联网 BSM (Basic Safety Message) 数据对象 (DO)：

1. **MPT (Merkle Patricia Trie)** - 原生以太坊两层 Trie 结构
2. **sMPT (Spatial-temporal MPT)** - 单层时空复合键 Trie
3. **BSI (Binary Spatial Index)** - 二维二叉哈希树

## 目录结构

```
Merkle/
├── CMakeLists.txt          # CMake 构建配置
├── build.sh                # 编译脚本
├── run_test.sh             # 测试运行脚本
├── README.md               # 本说明文档
├── include/                # 头文件
│   ├── types.h             # 基本类型定义
│   ├── do_object.h         # DO 数据对象
│   ├── rlp_encoder.h       # RLP 编解码
│   ├── mpt_tree.h          # MPT 树定义
│   ├── smpt_tree.h         # sMPT 树定义
│   ├── bsi_tree.h          # BSI 树定义
│   ├── csv_parser.h        # CSV 解析器
│   └── utils.h             # 工具函数
└── src/                    # 源文件
    ├── main.cpp            # 主测试程序
    ├── do_object.cpp
    ├── rlp_encoder.cpp
    ├── mpt_tree.cpp
    ├── smpt_tree.cpp
    ├── bsi_tree.cpp
    ├── csv_parser.cpp
    └── utils.cpp
```

## 三种树结构详解

### 1. MPT (原生以太坊两层 Trie)

**结构特点：**
- **两层 Trie 结构**：账户 Trie (State Trie) + 存储 Trie (Storage Trie)
- **账户 Trie**：
  - Key: 账户地址 (20B = 160bit)
  - Value: 账户状态 (包含 nonce, balance, storageRoot, codeHash)
- **存储 Trie**：
  - Key: DO 的哈希 (32B = 256bit)
  - Value: DO 的 RLP 编码

**DO 接入流程：**
1. 根据 carId 的哈希生成账户地址
2. 定位/创建对应账户的 Storage Trie
3. 用 DO 哈希作为 key 插入 RLP 编码
4. 更新 storageRoot
5. 将新的 storageRoot 写回账户 Trie

### 2. sMPT (单层时空复合键 Trie)

**结构特点：**
- **单层 Trie 结构**：不存在账户/存储两层
- **36 nibble 复合前缀键**：
  - 空间索引 (16 nibbles): regionCode(4) + gatewayCode(12)
  - 时间索引 (10 nibbles): 时间窗口结束时间的十六进制
  - DO 索引 (10 nibbles): 格式标识(1) + DOID哈希前缀(9)

**键生成规则：**
```
Key = FS(lng, lat) || FT(ts) || F_do(DO)

其中：
- FS(lng, lat) = regionCode || gatewayCode → 16 nibble
- FT(ts) = HexPad(slot_end(ts), 10) → 10 nibble  
- F_do(DO) = formatId || hash(DOID)[0:36bit] → 10 nibble
- slot_end(ts) = (⌊ts/Win⌋ + 1) × Win, Win = 1800秒
```

### 3. BSI (二维二叉哈希树)

**结构特点：**
- **二叉树结构**（非 Trie）
- 按空间维度 (经度/纬度) 交替分割
- 使用中位数作为分割点

**构建规则：**
1. 选择当前维度的中位数作为分割值
2. 小于分割值的数据点进入左子树
3. 大于等于分割值的数据点进入右子树
4. 维度交替：经度(0) → 纬度(1) → 经度(0) → ...
5. 当只剩一个数据点时创建叶子节点

## 环境要求

- **操作系统**: Ubuntu 22.04 LTS
- **架构**: x86_64
- **编译器**: GCC 11+ (支持 C++17)
- **依赖**: OpenSSL (libssl-dev)

## 安装依赖

```bash
# 更新包列表
sudo apt-get update

# 安装编译工具
sudo apt-get install -y build-essential cmake

# 安装 OpenSSL 开发库
sudo apt-get install -y libssl-dev
```

## 编译

```bash
# 方法 1: 使用构建脚本 (推荐)
chmod +x build.sh
./build.sh

# 方法 2: 手动编译
mkdir -p build
cd build
cmake ..
make -j$(nproc)
```

## 运行测试

```bash
# 方法 1: 使用测试脚本 (推荐)
chmod +x run_test.sh
./run_test.sh [csv_file] [query_count]

# 方法 2: 直接运行
./build/tree_comparison <csv_file> [query_count]

# 示例
./build/tree_comparison ../fisco/V2x/BSMTest.csv 100
./build/tree_comparison ../fisco/V2x/Test1000.csv 500
```

## 测试输出说明

程序会输出以下信息：

1. **DO 对象处理演示**: 展示单个 DO 的处理流程
2. **各树的测试结果**:
   - 插入时间
   - 精确查询时间
   - 范围查询时间 (sMPT 和 BSI)
   - 节点数/叶子数
   - 总大小
3. **结果汇总表格**: 对比三种树的性能
4. **大小对比分析**: 相对大小比例和吞吐量

## DO 数据结构

基于 V2X BSM (Basic Safety Message) 标准：

```cpp
struct DOObject {
    uint32_t msgCount;          // 消息计数
    std::string carId;          // 车辆ID (DOID)
    time_t timestamp;           // 时间戳
    Position3D position;        // 位置 (经纬度+海拔)
    uint16_t speed;             // 速度
    uint16_t heading;           // 航向
    // ... 其他字段 (制动状态、车辆尺寸等)
};
```

## RLP 编码

所有树的叶子节点都存储 DO 的 RLP (Recursive Length Prefix) 编码，这是以太坊使用的标准序列化格式。

## 代码架构

```
┌─────────────────┐
│   main.cpp      │  测试主程序
├─────────────────┤
│   csv_parser    │  CSV 数据加载
├─────────────────┤
│  mpt_tree.h/cpp │  MPT 两层 Trie
│  smpt_tree.h/cpp│  sMPT 单层 Trie  
│  bsi_tree.h/cpp │  BSI 二叉树
├─────────────────┤
│   do_object     │  DO 数据对象
│   rlp_encoder   │  RLP 编解码
├─────────────────┤
│   types.h       │  基本类型
│   utils.h       │  工具函数
└─────────────────┘
```

## 性能预期

| 特性 | MPT | sMPT | BSI |
|------|-----|------|-----|
| 插入复杂度 | O(log n) | O(log n) | O(log n) |
| 查询复杂度 | O(log n) | O(log n) | O(log n) |
| 范围查询 | 不支持 | 支持 | 支持 |
| 空间开销 | 高 (两层) | 中 | 低 |
| 时空查询 | - | 高效 | 高效 |

## 参考文献

1. 以太坊黄皮书 - MPT 结构定义
2. "On spatio-temporal blockchain query processing" (2019) - BSI 结构
3. 小论文 - sMPT 时空复合键设计

## License

MIT License
