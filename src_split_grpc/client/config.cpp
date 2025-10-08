#include "config.hpp"
#include <fstream>
#include <iostream>

void Config::Load(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open config file: " << filename << std::endl;
        return;
    }
    std::string line;
    while (std::getline(file, line)) {
        // 忽略注释和空行
        if (line.empty() || line[0] == '#') {
            continue;
        }
        size_t pos = line.find('=');
        if (pos != std::string::npos) {
            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);
            // 去除可能的前后空格
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);
            config_map_[key] = value;
        }
    }
    std::cout << "Config file loaded successfully." << std::endl;
}

std::string Config::Get(const std::string& key) {
    auto it = config_map_.find(key);
    if (it != config_map_.end()) {
        return it->second;
    }
    return ""; // or throw an exception
}