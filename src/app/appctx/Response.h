#pragma once

#include <json/json.h>
#include <string>
#include <memory>
#include <drogon/HttpResponse.h>
#include "../../config/MessageLoader.h"

using namespace drogon;

namespace appctx {

/**
 * Standard Response Entity
 * Based on kaj-fiber-rest-engine response format
 * Use struct with designated initializers for Go-like syntax
 */
struct Response {
    std::string name = "";
    std::string message = "";
    Json::Value data = Json::Value::null;
    Json::Value meta = Json::Value::null;
    int code = 200;
    
    // Static message loader instance
    static std::shared_ptr<config::MessageLoader> msgLoader_;

    /**
     * Auto-load message and code from msgLoader after initialization
     */
    void autoLoad() {
        if (msgLoader_ && !name.empty()) {
            // Only auto-load if message is empty (not custom)
            if (message.empty()) {
                message = msgLoader_->get(name);
            }
            code = msgLoader_->getCode(name);
        }
    }

    /**
     * Convert to JSON
     */
    Json::Value toJson() const {
        Json::Value json;
        json["name"] = name;
        json["message"] = message;
        
        // Only include data field if it has content
        if (!data.isNull() && !data.empty()) {
            json["data"] = data;
        }
        
        // Only include meta field if it has content
        if (!meta.isNull() && !meta.empty()) {
            json["meta"] = meta;
        }
        
        return json;
    }

    /**
     * Convert to HTTP Response with proper status code
     */
    HttpResponsePtr toHttpResponse() const {
        auto resp = HttpResponse::newHttpJsonResponse(toJson());
        resp->setStatusCode(static_cast<HttpStatusCode>(code));
        return resp;
    }
};

// Initialize static member
inline std::shared_ptr<config::MessageLoader> Response::msgLoader_ = nullptr;

} // namespace appctx
