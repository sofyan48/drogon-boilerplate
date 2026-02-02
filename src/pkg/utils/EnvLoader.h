#pragma once

#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>

namespace package {

/**
 * Simple .env file parser
 */
class EnvLoader {
private:
    std::unordered_map<std::string, std::string> env_;

    std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        size_t last = str.find_last_not_of(" \t\r\n");
        return str.substr(first, (last - first + 1));
    }

    std::string removeQuotes(const std::string& str) {
        std::string result = str;
        if (result.length() >= 2) {
            if ((result.front() == '"' && result.back() == '"') ||
                (result.front() == '\'' && result.back() == '\'')) {
                result = result.substr(1, result.length() - 2);
            }
        }
        return result;
    }

public:
    bool load(const std::string& filePath) {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            return false;
        }

        std::string line;
        while (std::getline(file, line)) {
            line = trim(line);
            
            // Skip empty lines and comments
            if (line.empty() || line[0] == '#') {
                continue;
            }

            // Find the = separator
            size_t pos = line.find('=');
            if (pos == std::string::npos) {
                continue;
            }

            std::string key = trim(line.substr(0, pos));
            std::string value = trim(line.substr(pos + 1));
            value = removeQuotes(value);

            env_[key] = value;
        }

        file.close();
        return true;
    }

    std::string get(const std::string& key, const std::string& defaultValue = "") const {
        auto it = env_.find(key);
        if (it != env_.end()) {
            return it->second;
        }
        return defaultValue;
    }

    int getInt(const std::string& key, int defaultValue = 0) const {
        auto value = get(key);
        if (value.empty()) {
            return defaultValue;
        }
        try {
            return std::stoi(value);
        } catch (...) {
            return defaultValue;
        }
    }

    double getDouble(const std::string& key, double defaultValue = 0.0) const {
        auto value = get(key);
        if (value.empty()) {
            return defaultValue;
        }
        try {
            return std::stod(value);
        } catch (...) {
            return defaultValue;
        }
    }

    bool has(const std::string& key) const {
        return env_.find(key) != env_.end();
    }
};

} // namespace package
