#include <iostream>
#include <chrono>
#include <iomanip>
#include <random>
#include <fstream>
#include <sstream>
#include "csv_parser.h"
#include "mpt_tree.h"
#include "smpt_tree.h"
#include "bsi_tree.h"
#include "utils.h"

using namespace merkle;

// 城市坐标范围定义
struct CityBounds {
    std::string cityName;
    std::string districtName;
    int32_t minLat, maxLat;
    int32_t minLng, maxLng;
};

// 预定义的城市行政区列表（用于测试数据生成）
// 坐标与 smpt_tree.cpp 中的 initHashMaps 保持一致
std::vector<CityBounds> g_regions = {
    // 上海 (30.5°-31.8°N, 1210°-1225°E)
    {"Shanghai", "Minhang", 309000000, 312000000, 1212000000, 1218000000},
    {"Shanghai", "Pudong", 310000000, 315000000, 1218000000, 1223000000},
    {"Shanghai", "Xuhui", 310000000, 312000000, 1213000000, 1216000000},
    {"Shanghai", "Jiading", 312000000, 315000000, 1210000000, 1214000000},
    {"Shanghai", "Songjiang", 308000000, 312000000, 1210000000, 1215000000},
    // 北京 (39.5°-41.0°N, 115.5°-117.5°E)
    {"Beijing", "Haidian", 398000000, 402000000, 1160000000, 1165000000},
    {"Beijing", "Chaoyang", 398000000, 402000000, 1164000000, 1170000000},
    {"Beijing", "Dongcheng", 398500000, 400500000, 1163000000, 1165000000},
    {"Beijing", "Fengtai", 396000000, 399000000, 1160000000, 1165000000},
    // 深圳 (22.3°-22.8°N, 113.5°-114.5°E)
    {"Shenzhen", "Nanshan", 224000000, 226000000, 1136000000, 1140000000},
    {"Shenzhen", "Futian", 224500000, 226000000, 1140000000, 1143000000},
    {"Shenzhen", "Baoan", 225000000, 228000000, 1135000000, 1140000000},
    // 广州 (22.8°-23.8°N, 113.0°-114.0°E)
    {"Guangzhou", "Tianhe", 231000000, 234000000, 1133000000, 1136000000},
    {"Guangzhou", "Panyu", 228000000, 231000000, 1132000000, 1137000000},
    // 杭州 (29.8°-30.5°N, 119.5°-120.5°E)
    {"Hangzhou", "Xihu", 301000000, 303000000, 1199000000, 1202000000},
    {"Hangzhou", "Binjiang", 300000000, 302000000, 1200000000, 1203000000},
    // 南京 (31.5°-32.5°N, 118.0°-119.5°E)
    {"Nanjing", "Xuanwu", 320000000, 322000000, 1187000000, 1190000000},
    {"Nanjing", "Jianye", 319000000, 321000000, 1184000000, 1187000000},
    // 苏州 (31.0°-32.0°N, 120.0°-121.5°E)
    {"Suzhou", "Gusu", 312000000, 314000000, 1204000000, 1207000000},
    {"Suzhou", "Wuzhong", 310000000, 313000000, 1202000000, 1207000000},
    // 成都 (30.3°-31.2°N, 103.5°-104.8°E)
    {"Chengdu", "Jinjiang", 305000000, 307000000, 1040000000, 1043000000},
    {"Chengdu", "Wuhou", 304500000, 306500000, 1038000000, 1041000000},
    // 武汉 (29.8°-31.2°N, 113.5°-115.0°E)
    {"Wuhan", "Wuchang", 303000000, 306000000, 1140000000, 1144000000},
    {"Wuhan", "Hankou", 304000000, 307000000, 1138000000, 1142000000},
};

// 生成随机的十六进制字符串
std::string generateRandomHex(size_t length) {
    static const char hexChars[] = "0123456789abcdef";
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    
    std::string result;
    result.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        result += hexChars[dis(gen)];
    }
    return result;
}

// 生成随机的 UUID
std::string generateRandomUUID() {
    return generateRandomHex(8) + "-" + generateRandomHex(4) + "-" + 
           generateRandomHex(4) + "-" + generateRandomHex(4) + "-" + 
           generateRandomHex(12);
}

// 生成测试数据 - 使用预定义城市区域
std::vector<DOObject> generateTestData(size_t count) {
    std::vector<DOObject> objects;
    objects.reserve(count);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    
    // 区域选择
    std::uniform_int_distribution<size_t> regionDist(0, g_regions.size() - 1);
    
    // 范围扰动
    std::uniform_int_distribution<int32_t> offsetDist(-500000, 500000);  // ±0.05°
    std::uniform_int_distribution<int32_t> rangeDist(500000, 3000000);   // 0.05° - 0.3° 范围
    
    // 时间范围 - 2024年
    std::uniform_int_distribution<time_t> timeDist(1704067200, 1735689600); // 2024-01-01 to 2024-12-31
    std::uniform_int_distribution<time_t> durationDist(1800, 7200);         // 30分钟 - 2小时
    
    // 数据量
    std::uniform_int_distribution<uint32_t> dataNumDist(100, 100000);
    
    // 厂商
    std::vector<std::string> manufacturers = {"BYD", "Tesla", "NIO", "XPENG", "BMW", "BENZ", "AUDI"};
    std::uniform_int_distribution<size_t> manuDist(0, manufacturers.size() - 1);
    
    for (size_t i = 0; i < count; ++i) {
        DOObject obj;
        
        // 选择区域
        const CityBounds& region = g_regions[regionDist(gen)];
        
        // DOID - 256-bit 哈希
        obj.doid = "0x" + generateRandomHex(64);
        
        // GatewayID - UUID
        obj.gatewayId = generateRandomUUID();
        
        // TimeStamp
        time_t startTime = timeDist(gen);
        time_t duration = durationDist(gen);
        obj.timestamp = startTime + duration;
        
        // MetaData
        obj.metaData.manufacturer = manufacturers[manuDist(gen)];
        obj.metaData.dataNum = dataNumDist(gen);
        obj.metaData.dataFormat = "BSM";  // 固定使用 BSM 格式
        obj.metaData.startTime = startTime;
        obj.metaData.endTime = startTime + duration;
        
        // 坐标范围 - 在选定区域内随机生成
        int32_t centerLat = (region.minLat + region.maxLat) / 2 + offsetDist(gen);
        int32_t centerLng = (region.minLng + region.maxLng) / 2 + offsetDist(gen);
        int32_t range = rangeDist(gen);
        
        // 确保在区域范围内
        centerLat = std::max(region.minLat, std::min(region.maxLat, centerLat));
        centerLng = std::max(region.minLng, std::min(region.maxLng, centerLng));
        
        obj.metaData.minLatitude = centerLat - range;
        obj.metaData.maxLatitude = centerLat + range;
        obj.metaData.minLongitude = centerLng - range;
        obj.metaData.maxLongitude = centerLng + range;
        
        // offChainPath
        obj.offChainPath = obj.metaData.manufacturer + "/GateWayTable/" + 
                           obj.gatewayId.substr(obj.gatewayId.length() - 12) + "/" +
                           std::to_string(obj.timestamp);
        
        // DataHash - 256-bit 哈希
        obj.dataHash = "0x" + generateRandomHex(64);
        
        // GatewaySig - 模拟签名
        obj.gatewaySig = "0x3045" + generateRandomHex(140);
        
        objects.push_back(obj);
    }
    
    return objects;
}

// 保存测试数据到 CSV
void saveTestDataToCSV(const std::vector<DOObject>& objects, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to create file: " << filename << std::endl;
        return;
    }
    
    // 写入头部
    file << "DOID,GateWayID,TimeStamp,Manufacturer,DataNum,DataFormat,startTime,endTime,"
         << "minLatitude,maxLatitude,minLongitude,maxLongitude,offChainPath,DataHash,GateWaySig\n";
    
    // 写入数据
    for (const auto& obj : objects) {
        file << obj.doid << ","
             << obj.gatewayId << ","
             << obj.timestamp << ","
             << obj.metaData.manufacturer << ","
             << obj.metaData.dataNum << ","
             << obj.metaData.dataFormat << ","
             << obj.metaData.startTime << ","
             << obj.metaData.endTime << ","
             << obj.metaData.minLatitude << ","
             << obj.metaData.maxLatitude << ","
             << obj.metaData.minLongitude << ","
             << obj.metaData.maxLongitude << ","
             << obj.offChainPath << ","
             << obj.dataHash << ","
             << obj.gatewaySig << "\n";
    }
    
    file.close();
    std::cout << "Saved " << objects.size() << " DO objects to " << filename << std::endl;
}

// 测试插入性能
void testInsertPerformance(const std::vector<DOObject>& objects) {
    std::cout << "\n===== 批量 DO 插入测试 =====" << std::endl;
    std::cout << "DO 数量: " << objects.size() << std::endl;
    std::cout << "数据格式: BSM (所有数据)" << std::endl;
    
    MPTTree mpt;
    sMPTTree smpt;
    BSITree bsi;
    
    // 初始化 sMPT 哈希映射表
    smpt.initHashMaps();
    
    // 测试 MPT 插入
    auto start = std::chrono::high_resolution_clock::now();
    for (const auto& obj : objects) {
        mpt.insert(obj);
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto mptTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    // 测试 sMPT 插入
    start = std::chrono::high_resolution_clock::now();
    for (const auto& obj : objects) {
        smpt.insert(obj);
    }
    end = std::chrono::high_resolution_clock::now();
    auto smptTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    // 测试 BSI 插入
    start = std::chrono::high_resolution_clock::now();
    for (const auto& obj : objects) {
        bsi.insert(obj);
    }
    end = std::chrono::high_resolution_clock::now();
    auto bsiTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    std::cout << "\n插入时间:" << std::endl;
    std::cout << "  MPT:  " << std::fixed << std::setprecision(2) 
              << mptTime / 1000.0 << " ms (" << mptTime / objects.size() << " μs/op)" << std::endl;
    std::cout << "  sMPT: " << smptTime / 1000.0 << " ms (" << smptTime / objects.size() << " μs/op)" << std::endl;
    std::cout << "  BSI:  " << bsiTime / 1000.0 << " ms (" << bsiTime / objects.size() << " μs/op)" << std::endl;
    
    // 打印树信息
    std::cout << "\n树结构信息:" << std::endl;
    mpt.printTree();
    std::cout << std::endl;
    smpt.printTree();
    std::cout << std::endl;
    bsi.printTree();
    
    // 存储大小比较
    std::cout << "\n存储大小比较:" << std::endl;
    size_t mptSize = mpt.getTotalSize();
    size_t smptSize = smpt.getTotalSize();
    size_t bsiSize = bsi.getTotalSize();
    
    std::cout << "  MPT:  " << std::fixed << std::setprecision(2) 
              << mptSize / 1024.0 << " KB (100%)" << std::endl;
    std::cout << "  sMPT: " << smptSize / 1024.0 << " KB (" 
              << (smptSize * 100.0 / mptSize) << "%)" << std::endl;
    std::cout << "  BSI:  " << bsiSize / 1024.0 << " KB (" 
              << (bsiSize * 100.0 / mptSize) << "%)" << std::endl;
}

// 测试查询性能
void testQueryPerformance(const std::vector<DOObject>& objects) {
    std::cout << "\n===== DO 查询测试 =====" << std::endl;
    
    // 先插入所有数据
    MPTTree mpt;
    sMPTTree smpt;
    BSITree bsi;
    
    smpt.initHashMaps();
    
    for (const auto& obj : objects) {
        mpt.insert(obj);
        smpt.insert(obj);
        bsi.insert(obj);
    }
    
    // 随机选择一些对象进行精确查询
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, objects.size() - 1);
    
    const size_t queryCount = std::min(size_t(100), objects.size());
    std::vector<size_t> queryIndices;
    for (size_t i = 0; i < queryCount; ++i) {
        queryIndices.push_back(dist(gen));
    }
    
    std::cout << "精确查询次数: " << queryCount << std::endl;
    
    // 测试 MPT 查询
    size_t mptFound = 0;
    auto start = std::chrono::high_resolution_clock::now();
    for (size_t idx : queryIndices) {
        Bytes value;
        if (mpt.find(objects[idx], value)) {
            mptFound++;
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto mptTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    // 测试 sMPT 查询
    size_t smptFound = 0;
    start = std::chrono::high_resolution_clock::now();
    for (size_t idx : queryIndices) {
        Bytes value;
        if (smpt.find(objects[idx], value)) {
            smptFound++;
        }
    }
    end = std::chrono::high_resolution_clock::now();
    auto smptTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    // 测试 BSI 查询
    size_t bsiFound = 0;
    start = std::chrono::high_resolution_clock::now();
    for (size_t idx : queryIndices) {
        Bytes value;
        if (bsi.find(objects[idx], value)) {
            bsiFound++;
        }
    }
    end = std::chrono::high_resolution_clock::now();
    auto bsiTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    std::cout << "\n精确查询结果:" << std::endl;
    std::cout << "  MPT:  " << mptFound << "/" << queryCount << " found, " 
              << mptTime / 1000.0 << " ms (" << mptTime / queryCount << " μs/op)" << std::endl;
    std::cout << "  sMPT: " << smptFound << "/" << queryCount << " found, " 
              << smptTime / 1000.0 << " ms (" << smptTime / queryCount << " μs/op)" << std::endl;
    std::cout << "  BSI:  " << bsiFound << "/" << queryCount << " found, " 
              << bsiTime / 1000.0 << " ms (" << bsiTime / queryCount << " μs/op)" << std::endl;
    
    // 测试按城市查询 (sMPT 特有)
    std::cout << "\n===== sMPT 城市级查询测试 =====" << std::endl;
    
    // 调试：查看树结构
    std::cout << "树根节点类型: " << smpt.getRootNodeType() << " (0=LEAF, 1=EXTENSION, 2=BRANCH)" << std::endl;
    auto rootPath = smpt.getRootNodePath();
    if (!rootPath.empty()) {
        std::cout << "树根节点路径: ";
        for (auto n : rootPath) std::cout << std::hex << (int)n;
        std::cout << std::dec << std::endl;
    }
    auto childTypes = smpt.getRootChildTypes();
    std::cout << "子节点信息: ";
    for (auto t : childTypes) {
        if (t >= 100) {
            std::cout << "branch[" << (t-100) << "] ";
        } else {
            std::cout << "type=" << t << " ";
        }
    }
    std::cout << std::endl;
    
    // 验证 collectAllEntries 能正确收集所有条目
    std::cout << "collectAllEntries 收集总数: " << smpt.countAllEntries() << std::endl;
    
    // 先统计实际数据分布
    std::map<uint8_t, int> cityDistribution;
    for (const auto& obj : objects) {
        auto key = smpt.generateCompositeKeyDebug(obj);
        uint8_t cityCode = (key[0] << 4) | key[1];
        cityDistribution[cityCode]++;
    }
    
    std::cout << "数据分布统计:" << std::endl;
    
    // 定义城市代码映射
    std::vector<std::pair<std::string, uint8_t>> cities = {
        {"北京", 0x01}, {"上海", 0x02}, {"深圳", 0x03}, {"广州", 0x04},
        {"杭州", 0x05}, {"南京", 0x06}, {"苏州", 0x07}, {"成都", 0x08},
        {"重庆", 0x09}, {"武汉", 0x0A}, {"未知", 0x00}
    };
    
    for (const auto& city : cities) {
        int count = cityDistribution[city.second];
        if (count > 0) {
            std::cout << "  " << city.first << " (0x" << std::hex << (int)city.second << std::dec 
                      << "): " << count << " objects" << std::endl;
        }
    }
    
    std::cout << "\n按城市查询结果:" << std::endl;
    size_t totalCityResults = 0;
    for (const auto& city : cities) {
        if (cityDistribution[city.second] == 0) continue;
        
        start = std::chrono::high_resolution_clock::now();
        auto results = smpt.queryByCity(city.second);
        end = std::chrono::high_resolution_clock::now();
        auto queryTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
        
        std::cout << "  " << city.first << " (0x" << std::hex << (int)city.second << std::dec 
                  << "): 查询 " << results.size() << " / 预期 " << cityDistribution[city.second] 
                  << ", " << queryTime / 1000.0 << " ms" << std::endl;
        totalCityResults += results.size();
    }
    std::cout << "城市查询总数: " << totalCityResults << " / " << objects.size() << std::endl;
    
    // 测试范围查询
    std::cout << "\n===== 空间范围查询测试 =====" << std::endl;
    
    // 上海闵行区域
    int32_t minLat = 309000000;
    int32_t maxLat = 312000000;
    int32_t minLng = 1212000000;
    int32_t maxLng = 1216000000;
    
    // sMPT 范围查询
    start = std::chrono::high_resolution_clock::now();
    auto smptResults = smpt.rangeQuery(0, INT64_MAX, 0, INT64_MAX, minLat, maxLat, minLng, maxLng);
    end = std::chrono::high_resolution_clock::now();
    auto smptRangeTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    // BSI 范围查询
    start = std::chrono::high_resolution_clock::now();
    auto bsiResults = bsi.rangeQuery(minLat, maxLat, minLng, maxLng);
    end = std::chrono::high_resolution_clock::now();
    auto bsiRangeTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    std::cout << "  查询区域: 上海闵行 (30.9°-31.2°N, 121.2°-121.6°E)" << std::endl;
    std::cout << "  sMPT: " << smptResults.size() << " results, " 
              << smptRangeTime / 1000.0 << " ms" << std::endl;
    std::cout << "  BSI:  " << bsiResults.size() << " results, " 
              << bsiRangeTime / 1000.0 << " ms" << std::endl;
}

// 综合性能测试 - 测试不同数据量下的各项指标
void testComprehensivePerformance() {
    std::cout << "\n" << std::string(100, '=') << std::endl;
    std::cout << "   综合性能测试: 插入时间、存储大小、精确查询、城市查询" << std::endl;
    std::cout << std::string(100, '=') << std::endl;
    
    std::vector<size_t> sizes = {1000, 5000, 10000, 15000, 20000, 25000};
    
    // 存储结果
    struct TestResult {
        size_t count;
        // 插入时间 (ms)
        double mptInsertTime, smptInsertTime, bsiInsertTime;
        // 存储大小 (KB)
        double mptSize, smptSize, bsiSize;
        // 精确查询时间 (μs/op)
        double mptQueryTime, smptQueryTime, bsiQueryTime;
        // 城市查询时间 (ms)
        double cityQueryTime;
        size_t cityQueryCount;
        // 范围查询时间 (ms)
        double mptRangeTime, smptRangeTime, bsiRangeTime;
        size_t mptRangeCount, smptRangeCount, bsiRangeCount;
    };
    
    std::vector<TestResult> results;
    
    for (size_t size : sizes) {
        std::cout << "\n>>> 测试 DO 数量: " << size << " ..." << std::endl;
        
        TestResult result;
        result.count = size;
        
        // 生成测试数据
        auto objects = generateTestData(size);
        
        MPTTree mpt;
        sMPTTree smpt;
        BSITree bsi;
        smpt.initHashMaps();
        
        // ===== 1. 测试插入时间 =====
        auto start = std::chrono::high_resolution_clock::now();
        for (const auto& obj : objects) {
            mpt.insert(obj);
        }
        auto end = std::chrono::high_resolution_clock::now();
        result.mptInsertTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
        
        start = std::chrono::high_resolution_clock::now();
        for (const auto& obj : objects) {
            smpt.insert(obj);
        }
        end = std::chrono::high_resolution_clock::now();
        result.smptInsertTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
        
        start = std::chrono::high_resolution_clock::now();
        for (const auto& obj : objects) {
            bsi.insert(obj);
        }
        end = std::chrono::high_resolution_clock::now();
        result.bsiInsertTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
        
        // ===== 2. 存储大小 =====
        result.mptSize = mpt.getTotalSize() / 1024.0;
        result.smptSize = smpt.getTotalSize() / 1024.0;
        result.bsiSize = bsi.getTotalSize() / 1024.0;
        
        // ===== 3. 精确查询时间 =====
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<size_t> dist(0, objects.size() - 1);
        
        const size_t queryCount = 100;
        std::vector<size_t> queryIndices;
        for (size_t i = 0; i < queryCount; ++i) {
            queryIndices.push_back(dist(gen));
        }
        
        // MPT 精确查询
        start = std::chrono::high_resolution_clock::now();
        for (size_t idx : queryIndices) {
            Bytes value;
            mpt.find(objects[idx], value);
        }
        end = std::chrono::high_resolution_clock::now();
        result.mptQueryTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / (double)queryCount;
        
        // sMPT 精确查询
        start = std::chrono::high_resolution_clock::now();
        for (size_t idx : queryIndices) {
            Bytes value;
            smpt.find(objects[idx], value);
        }
        end = std::chrono::high_resolution_clock::now();
        result.smptQueryTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / (double)queryCount;
        
        // BSI 精确查询
        start = std::chrono::high_resolution_clock::now();
        for (size_t idx : queryIndices) {
            Bytes value;
            bsi.find(objects[idx], value);
        }
        end = std::chrono::high_resolution_clock::now();
        result.bsiQueryTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / (double)queryCount;
        
        // ===== 4. 城市查询时间 =====
        // 统计数据分布
        std::map<uint8_t, int> cityDistribution;
        for (const auto& obj : objects) {
            auto key = smpt.generateCompositeKeyDebug(obj);
            uint8_t cityCode = (key[0] << 4) | key[1];
            cityDistribution[cityCode]++;
        }
        
        // 城市代码列表
        std::vector<uint8_t> cityCodes = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x0A};
        
        result.cityQueryCount = 0;
        start = std::chrono::high_resolution_clock::now();
        for (uint8_t code : cityCodes) {
            if (cityDistribution[code] > 0) {
                auto cityResults = smpt.queryByCity(code);
                result.cityQueryCount += cityResults.size();
            }
        }
        end = std::chrono::high_resolution_clock::now();
        result.cityQueryTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
        
        // ===== 5. 范围查询时间 =====
        // 定义多个查询区域（不同城市的区域）
        struct QueryRegion {
            std::string name;
            int32_t minLat, maxLat, minLng, maxLng;
        };
        
        std::vector<QueryRegion> queryRegions = {
            {"上海", 309000000, 315000000, 1210000000, 1223000000},      // 上海全域
            {"北京", 396000000, 402000000, 1160000000, 1170000000},      // 北京全域
            {"深圳", 224000000, 228000000, 1135000000, 1143000000},      // 深圳全域
            {"成都", 304500000, 307000000, 1038000000, 1043000000},      // 成都全域
        };
        
        // 对多个区域执行范围查询并统计总时间
        result.mptRangeCount = 0;
        result.smptRangeCount = 0;
        result.bsiRangeCount = 0;
        
        // MPT 范围查询
        start = std::chrono::high_resolution_clock::now();
        for (const auto& region : queryRegions) {
            auto mptResults = mpt.rangeQuery(region.minLat, region.maxLat, region.minLng, region.maxLng);
            result.mptRangeCount += mptResults.size();
        }
        end = std::chrono::high_resolution_clock::now();
        result.mptRangeTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
        
        // sMPT 范围查询
        start = std::chrono::high_resolution_clock::now();
        for (const auto& region : queryRegions) {
            auto smptResults = smpt.rangeQuery(0, INT64_MAX, 0, INT64_MAX, 
                                                region.minLat, region.maxLat, region.minLng, region.maxLng);
            result.smptRangeCount += smptResults.size();
        }
        end = std::chrono::high_resolution_clock::now();
        result.smptRangeTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
        
        // BSI 范围查询
        start = std::chrono::high_resolution_clock::now();
        for (const auto& region : queryRegions) {
            auto bsiResults = bsi.rangeQuery(region.minLat, region.maxLat, region.minLng, region.maxLng);
            result.bsiRangeCount += bsiResults.size();
        }
        end = std::chrono::high_resolution_clock::now();
        result.bsiRangeTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
        
        results.push_back(result);
        
        std::cout << "   完成! 城市查询: " << result.cityQueryCount << "/" << size 
                  << ", 范围查询: " << result.bsiRangeCount << std::endl;
    }
    
    // ===== 打印结果表格 =====
    
    // 1. 插入时间表格
    std::cout << "\n" << std::string(80, '-') << std::endl;
    std::cout << "【插入时间 (ms)】" << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    std::cout << std::setw(10) << "DO数量" 
              << std::setw(15) << "MPT"
              << std::setw(15) << "sMPT"
              << std::setw(15) << "BSI"
              << std::setw(15) << "sMPT/MPT"
              << std::setw(15) << "BSI/MPT" << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    
    for (const auto& r : results) {
        std::cout << std::setw(10) << r.count
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.mptInsertTime
                  << std::setw(15) << r.smptInsertTime
                  << std::setw(15) << r.bsiInsertTime
                  << std::setw(14) << std::setprecision(1) << (r.smptInsertTime / r.mptInsertTime * 100) << "%"
                  << std::setw(14) << (r.bsiInsertTime / r.mptInsertTime * 100) << "%" << std::endl;
    }
    
    // 2. 存储大小表格
    std::cout << "\n" << std::string(80, '-') << std::endl;
    std::cout << "【存储大小 (KB)】" << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    std::cout << std::setw(10) << "DO数量" 
              << std::setw(15) << "MPT"
              << std::setw(15) << "sMPT"
              << std::setw(15) << "BSI"
              << std::setw(15) << "sMPT/MPT"
              << std::setw(15) << "BSI/MPT" << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    
    for (const auto& r : results) {
        std::cout << std::setw(10) << r.count
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.mptSize
                  << std::setw(15) << r.smptSize
                  << std::setw(15) << r.bsiSize
                  << std::setw(14) << std::setprecision(1) << (r.smptSize / r.mptSize * 100) << "%"
                  << std::setw(14) << (r.bsiSize / r.mptSize * 100) << "%" << std::endl;
    }
    
    // 3. 精确查询时间表格
    std::cout << "\n" << std::string(80, '-') << std::endl;
    std::cout << "【精确查询时间 (μs/op)】 - 100次查询平均" << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    std::cout << std::setw(10) << "DO数量" 
              << std::setw(15) << "MPT"
              << std::setw(15) << "sMPT"
              << std::setw(15) << "BSI"
              << std::setw(15) << "sMPT/MPT"
              << std::setw(15) << "BSI/MPT" << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    
    for (const auto& r : results) {
        std::cout << std::setw(10) << r.count
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.mptQueryTime
                  << std::setw(15) << r.smptQueryTime
                  << std::setw(15) << r.bsiQueryTime
                  << std::setw(14) << std::setprecision(1) << (r.smptQueryTime / r.mptQueryTime * 100) << "%"
                  << std::setw(14) << (r.bsiQueryTime / r.mptQueryTime * 100) << "%" << std::endl;
    }
    
    // 4. 城市查询时间表格 (仅sMPT)
    std::cout << "\n" << std::string(60, '-') << std::endl;
    std::cout << "【sMPT 城市查询时间 (ms)】 - 9个城市总查询时间" << std::endl;
    std::cout << std::string(60, '-') << std::endl;
    std::cout << std::setw(10) << "DO数量" 
              << std::setw(20) << "查询结果数"
              << std::setw(20) << "查询时间(ms)"
              << std::setw(20) << "μs/DO" << std::endl;
    std::cout << std::string(60, '-') << std::endl;
    
    for (const auto& r : results) {
        double usPerDO = (r.cityQueryTime * 1000.0) / r.cityQueryCount;
        std::cout << std::setw(10) << r.count
                  << std::setw(20) << r.cityQueryCount
                  << std::setw(20) << std::fixed << std::setprecision(2) << r.cityQueryTime
                  << std::setw(20) << std::setprecision(3) << usPerDO << std::endl;
    }
    
    // 5. 范围查询时间表格 (三种结构对比)
    std::cout << "\n" << std::string(95, '-') << std::endl;
    std::cout << "【范围查询时间 (ms)】 - 4个城市区域查询总时间" << std::endl;
    std::cout << std::string(95, '-') << std::endl;
    std::cout << std::setw(10) << "DO数量" 
              << std::setw(15) << "MPT"
              << std::setw(15) << "sMPT"
              << std::setw(15) << "BSI"
              << std::setw(12) << "结果数"
              << std::setw(15) << "sMPT/MPT"
              << std::setw(15) << "BSI/MPT" << std::endl;
    std::cout << std::string(95, '-') << std::endl;
    
    for (const auto& r : results) {
        std::cout << std::setw(10) << r.count
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.mptRangeTime
                  << std::setw(15) << r.smptRangeTime
                  << std::setw(15) << r.bsiRangeTime
                  << std::setw(12) << r.bsiRangeCount
                  << std::setw(14) << std::setprecision(1) << (r.smptRangeTime / r.mptRangeTime * 100) << "%"
                  << std::setw(14) << (r.bsiRangeTime / r.mptRangeTime * 100) << "%" << std::endl;
    }
}

// 打印键编码示例
void printKeyEncodingExample(const DOObject& obj, sMPTTree& smpt) {
    std::cout << "\n===== sMPT 键编码示例 =====" << std::endl;
    std::cout << "DO 对象:" << std::endl;
    std::cout << "  DOID: " << obj.doid.substr(0, 20) << "..." << std::endl;
    std::cout << "  GatewayID: " << obj.gatewayId << std::endl;
    std::cout << "  EndTime: " << obj.metaData.endTime << " (0x" 
              << std::hex << obj.metaData.endTime << std::dec << ")" << std::endl;
    std::cout << "  DataFormat: " << obj.metaData.dataFormat << std::endl;
    
    // 使用 int64_t 避免溢出
    int64_t centerLat = (static_cast<int64_t>(obj.metaData.minLatitude) + 
                         static_cast<int64_t>(obj.metaData.maxLatitude)) / 2;
    int64_t centerLng = (static_cast<int64_t>(obj.metaData.minLongitude) + 
                         static_cast<int64_t>(obj.metaData.maxLongitude)) / 2;
    std::cout << "  Latitude range: [" << obj.metaData.minLatitude << ", " << obj.metaData.maxLatitude << "]" << std::endl;
    std::cout << "  Longitude range: [" << obj.metaData.minLongitude << ", " << obj.metaData.maxLongitude << "]" << std::endl;
    std::cout << "  Center: (" << (centerLat / 10000000.0) << "°N, " 
              << (centerLng / 10000000.0) << "°E)" << std::endl;
    
    std::cout << "\n36-nibble 键格式:" << std::endl;
    std::cout << "  [2 城市][2 行政区][12 网关UUID后48bits][10 结束时间][1 数据格式][9 DOID索引]" << std::endl;
    
    // 显示实际生成的键
    auto key = smpt.generateCompositeKeyDebug(obj);
    std::cout << "\n生成的键 (前16 nibbles): ";
    for (size_t i = 0; i < std::min(size_t(16), key.size()); ++i) {
        std::cout << std::hex << (int)key[i];
    }
    std::cout << std::dec << std::endl;
    
    uint8_t cityCode = (key[0] << 4) | key[1];
    uint8_t districtCode = (key[2] << 4) | key[3];
    std::cout << "  城市代码: 0x" << std::hex << (int)cityCode << std::dec << std::endl;
    std::cout << "  行政区代码: 0x" << std::hex << (int)districtCode << std::dec << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "========================================" << std::endl;
    std::cout << "   Merkle 树结构性能比较测试" << std::endl;
    std::cout << "   DO 数据对象 (聚合数据 - BSM)" << std::endl;
    std::cout << "========================================" << std::endl;
    
    // 直接运行综合性能测试
    testComprehensivePerformance();
    
    std::cout << "\n测试完成!" << std::endl;
    
    return 0;
}
