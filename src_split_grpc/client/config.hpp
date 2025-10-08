
#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <unordered_map>

class Config {
public:
    // 加载并解析配置文件
    void Load(const std::string& filename);
    // 获取指定键的值
    std::string Get(const std::string& key);

private:
    std::unordered_map<std::string, std::string> config_map_;
};

#endif // CONFIG_HPP