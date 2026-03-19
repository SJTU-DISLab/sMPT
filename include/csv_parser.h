#pragma once

#include "do_object.h"
#include <string>
#include <vector>
#include <fstream>

namespace merkle {

/**
 * CSV 文件解析器
 * 解析 BSM 格式的 CSV 数据
 */
class CSVParser {
public:
    /**
     * 从 CSV 文件加载 DO 对象列表
     * @param filename CSV 文件路径
     * @return DO 对象列表
     */
    static std::vector<DOObject> loadFromFile(const std::string& filename);
    
    /**
     * 解析单行 CSV 数据
     * @param line CSV 行
     * @param header CSV 头部 (列名)
     * @return DO 对象
     */
    static DOObject parseLine(const std::string& line, const std::vector<std::string>& header);
    
private:
    /**
     * 分割 CSV 行，正确处理引号和嵌套 JSON
     */
    static std::vector<std::string> splitCSVLine(const std::string& line);
    
    /**
     * 解析 JSON 格式的 Position3D
     */
    static Position3D parsePosition3D(const std::string& json);
    
    /**
     * 解析时间戳字符串
     * 格式: "YYYY-MM-DD HH:MM:SS"
     */
    static time_t parseTimestamp(const std::string& timeStr);
    
    /**
     * 从 JSON 字符串中提取整数值
     */
    static int extractJsonInt(const std::string& json, const std::string& key);
    
    /**
     * 从 JSON 字符串中提取布尔值
     */
    static bool extractJsonBool(const std::string& json, const std::string& key);
    
    /**
     * 去除字符串首尾的空白和引号
     */
    static std::string trim(const std::string& str);
    
    /**
     * 清理 JSON 字符串中的转义字符
     */
    static std::string cleanJson(const std::string& json);
};

} // namespace merkle
