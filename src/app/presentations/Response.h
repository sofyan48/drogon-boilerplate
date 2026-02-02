#pragma once

#include <string>
#include <json/json.h>

namespace presentations {

/**
 * User Response Model
 */
struct UserResponse {
    int id;
    std::string name;
    std::string email;
    std::string created_at;
    std::string updated_at;

    Json::Value toJson() const {
        Json::Value json;
        json["id"] = id;
        json["name"] = name;
        json["email"] = email;
        json["created_at"] = created_at;
        json["updated_at"] = updated_at;
        return json;
    }
};

} // namespace presentations
