#pragma once

#include <json/json.h>
#include <string>
#include <iostream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace package {

/**
 * JSON Logger
 * Logs messages in JSON format
 */
class Logger {
public:
    enum Level {
        DEBUG,
        INFO,
        WARNING,
        ERROR
    };

private:
    Level minLevel_;

    std::string getCurrentTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    std::string levelToString(Level level) {
        switch (level) {
            case DEBUG: return "DEBUG";
            case INFO: return "INFO";
            case WARNING: return "WARNING";
            case ERROR: return "ERROR";
            default: return "UNKNOWN";
        }
    }

    void log(Level level, const std::string& message, const Json::Value& extra = Json::Value()) {
        if (level < minLevel_) {
            return;
        }

        Json::Value logEntry;
        logEntry["timestamp"] = getCurrentTimestamp();
        logEntry["level"] = levelToString(level);
        logEntry["message"] = message;
        
        if (!extra.isNull() && !extra.empty()) {
            logEntry["extra"] = extra;
        }

        Json::StreamWriterBuilder builder;
        builder["indentation"] = "";
        std::cout << Json::writeString(builder, logEntry) << std::endl;
    }

public:
    Logger(Level minLevel = INFO) : minLevel_(minLevel) {}

    void setMinLevel(Level level) {
        minLevel_ = level;
    }

    void debug(const std::string& message, const Json::Value& extra = Json::Value()) {
        log(DEBUG, message, extra);
    }

    void info(const std::string& message, const Json::Value& extra = Json::Value()) {
        log(INFO, message, extra);
    }

    void warning(const std::string& message, const Json::Value& extra = Json::Value()) {
        log(WARNING, message, extra);
    }

    void error(const std::string& message, const Json::Value& extra = Json::Value()) {
        log(ERROR, message, extra);
    }
};

} // namespace package
