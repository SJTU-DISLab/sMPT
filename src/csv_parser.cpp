#include "csv_parser.h"
#include <sstream>
#include <algorithm>
#include <ctime>
#include <iostream>
#include <unordered_map>

namespace merkle {

std::string CSVParser::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n\"");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n\"");
    return str.substr(start, end - start + 1);
}

std::vector<std::string> CSVParser::splitCSVLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        
        if (c == '"') {
            if (!inQuotes) {
                inQuotes = true;
            } else if (i + 1 < line.size() && line[i+1] == '"') {
                field += '"';
                ++i;
            } else {
                inQuotes = false;
            }
        } else if (c == ',' && !inQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += c;
        }
    }
    
    fields.push_back(trim(field));
    return fields;
}

DOObject CSVParser::parseLine(const std::string& line, const std::vector<std::string>& header) {
    DOObject obj;
    
    std::vector<std::string> fields = splitCSVLine(line);
    
    if (fields.size() < header.size()) {
        return obj;
    }
    
    // 创建字段名到值的映射
    std::unordered_map<std::string, std::string> fieldMap;
    for (size_t i = 0; i < header.size() && i < fields.size(); ++i) {
        fieldMap[header[i]] = fields[i];
    }
    
    try {
        // DOID
        if (fieldMap.count("DOID")) {
            obj.doid = fieldMap["DOID"];
        }
        
        // GateWayID
        if (fieldMap.count("GateWayID")) {
            obj.gatewayId = fieldMap["GateWayID"];
        }
        
        // TimeStamp
        if (fieldMap.count("TimeStamp")) {
            obj.timestamp = static_cast<time_t>(std::stoll(fieldMap["TimeStamp"]));
        }
        
        // Manufacturer
        if (fieldMap.count("Manufacturer")) {
            obj.metaData.manufacturer = fieldMap["Manufacturer"];
        }
        
        // DataNum
        if (fieldMap.count("DataNum")) {
            obj.metaData.dataNum = static_cast<uint32_t>(std::stoul(fieldMap["DataNum"]));
        }
        
        // DataFormat
        if (fieldMap.count("DataFormat")) {
            obj.metaData.dataFormat = fieldMap["DataFormat"];
        }
        
        // startTime
        if (fieldMap.count("startTime")) {
            obj.metaData.startTime = static_cast<time_t>(std::stoll(fieldMap["startTime"]));
        }
        
        // endTime
        if (fieldMap.count("endTime")) {
            obj.metaData.endTime = static_cast<time_t>(std::stoll(fieldMap["endTime"]));
        }
        
        // minLatitude
        if (fieldMap.count("minLatitude")) {
            obj.metaData.minLatitude = std::stoi(fieldMap["minLatitude"]);
        }
        
        // maxLatitude
        if (fieldMap.count("maxLatitude")) {
            obj.metaData.maxLatitude = std::stoi(fieldMap["maxLatitude"]);
        }
        
        // minLongitude
        if (fieldMap.count("minLongitude")) {
            obj.metaData.minLongitude = std::stoi(fieldMap["minLongitude"]);
        }
        
        // maxLongitude
        if (fieldMap.count("maxLongitude")) {
            obj.metaData.maxLongitude = std::stoi(fieldMap["maxLongitude"]);
        }
        
        // offChainPath
        if (fieldMap.count("offChainPath")) {
            obj.offChainPath = fieldMap["offChainPath"];
        }
        
        // DataHash
        if (fieldMap.count("DataHash")) {
            obj.dataHash = fieldMap["DataHash"];
        }
        
        // GateWaySig
        if (fieldMap.count("GateWaySig")) {
            obj.gatewaySig = fieldMap["GateWaySig"];
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error parsing line: " << e.what() << std::endl;
    }
    
    return obj;
}

std::vector<DOObject> CSVParser::loadFromFile(const std::string& filename) {
    std::vector<DOObject> objects;
    
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return objects;
    }
    
    std::string line;
    std::vector<std::string> header;
    
    // 读取头部
    if (std::getline(file, line)) {
        header = splitCSVLine(line);
    }
    
    // 读取数据行
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        DOObject obj = parseLine(line, header);
        if (!obj.doid.empty()) {
            objects.push_back(obj);
        }
    }
    
    file.close();
    
    std::cout << "Loaded " << objects.size() << " DO objects from " << filename << std::endl;
    return objects;
}

} // namespace merkle
