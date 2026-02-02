#pragma once

#include "../../appctx/Response.h"
#include "../../../config/MessageLoader.h"
#include "../../../pkg/logger/Logger.h"
#include <memory>
#include <drogon/drogon.h>

using namespace drogon;

namespace usecase {

/**
 * Health Usecase
 * Handles health check request processing
 */
class HealthUsecase {
private:
    std::shared_ptr<package::Logger> logger_;
    std::shared_ptr<config::MessageLoader> msgLoader_;

public:
    HealthUsecase(
        std::shared_ptr<package::Logger> logger,
        std::shared_ptr<config::MessageLoader> msgLoader
    );

    /**
     * Get health status of the application
     */
    appctx::Response checkHealth();
};

} // namespace usecase
