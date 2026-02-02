#pragma once

#include "../pkg/logger/Logger.h"
#include <yaml-cpp/yaml.h>
#include <string>
#include <map>
#include <memory>

namespace config {

struct MessageContent {
    std::string lang;
    std::string text;
};

struct Message {
    std::string name;
    int code;
    std::map<std::string, MessageContent> contents;
};

/**
 * Message Loader
 * Loads messages from msg.yaml file
 */
class MessageLoader {
private:
    std::map<std::string, Message> messages_;
    std::shared_ptr<package::Logger> logger_;
    std::string defaultLang_;

public:
    MessageLoader(
        std::shared_ptr<package::Logger> logger,
        const std::string& defaultLang = "en"
    ) : logger_(logger), defaultLang_(defaultLang) {}

    /**
     * Load messages from yaml file
     */
    bool load(const std::string& filePath) {
        try {
            YAML::Node config = YAML::LoadFile(filePath);
            
            if (!config["messages"]) {
                logger_->error("No 'messages' key found in yaml file");
                return false;
            }

            for (const auto& item : config["messages"]) {
                Message msg;
                msg.name = item["name"].as<std::string>();
                msg.code = item["code"].as<int>();

                // Load contents
                for (const auto& content : item["contents"]) {
                    MessageContent mc;
                    mc.lang = content["lang"].as<std::string>();
                    mc.text = content["text"].as<std::string>();
                    msg.contents[mc.lang] = mc;
                }

                messages_[msg.name] = msg;
            }

            logger_->info("Loaded " + std::to_string(messages_.size()) + " messages from " + filePath);
            return true;
        } catch (const YAML::Exception& e) {
            logger_->error("Failed to load messages: " + std::string(e.what()));
            return false;
        }
    }

    /**
     * Get message text by name and language
     */
    std::string get(const std::string& name, const std::string& lang = "") {
        std::string useLang = lang.empty() ? defaultLang_ : lang;
        
        auto it = messages_.find(name);
        if (it != messages_.end()) {
            auto contentIt = it->second.contents.find(useLang);
            if (contentIt != it->second.contents.end()) {
                return contentIt->second.text;
            }
        }
        
        return "";
    }

    /**
     * Get message code by name
     */
    int getCode(const std::string& name) {
        auto it = messages_.find(name);
        if (it != messages_.end()) {
            return it->second.code;
        }
        return 200; // Default
    }
};

} // namespace config
