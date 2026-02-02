#pragma once

#include <string>
#include <json/json.h>

namespace presentations {

/**
 * User Request Model
 */
struct UserRequest {
    std::string name;
    std::string email;

    void fromJson(const Json::Value& json) {
        if (json.isMember("name")) {
            name = json["name"].asString();
        }
        if (json.isMember("email")) {
            email = json["email"].asString();
        }
    }

    Json::Value toJson() const {
        Json::Value json;
        json["name"] = name;
        json["email"] = email;
        return json;
    }
};

} // namespace presentations
