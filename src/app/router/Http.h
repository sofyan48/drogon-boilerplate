#pragma once

#include "../../pkg/logger/Logger.h"
#include <drogon/drogon.h>
#include <memory>

using namespace drogon;

namespace router {

class AppRouter;

class Http {
private:
    std::shared_ptr<package::Logger> logger_;
    std::shared_ptr<AppRouter> appRouter_;

public:
    Http(std::shared_ptr<package::Logger> logger, std::shared_ptr<AppRouter> appRouter) 
        : logger_(logger), appRouter_(appRouter) {}

    void registerRoutes();
};

} // namespace router
