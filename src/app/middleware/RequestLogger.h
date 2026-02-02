#pragma once

#include "../../pkg/logger/Logger.h"
#include <drogon/drogon.h>
#include <memory>

using namespace drogon;

namespace middleware {

/**
 * HTTP Request Logger - Provides global request logging via PreRoutingAdvice
 */
class RequestLogger {
public:
    static std::shared_ptr<package::Logger> logger_;

    static void setLogger(std::shared_ptr<package::Logger> logger) {
        logger_ = logger;
    }
};

// Initialize static member
std::shared_ptr<package::Logger> RequestLogger::logger_ = nullptr;

} // namespace middleware
