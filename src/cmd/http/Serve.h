#pragma once

#include "../../app/router/AppRouter.h"
#include "../../bootstrap/Database.h"
#include "../../config/MessageLoader.h"
#include "../../pkg/logger/Logger.h"
#include "../../pkg/utils/EnvLoader.h"
#include "../../app/appctx/Response.h"
#include <drogon/drogon.h>
#include <memory>

using namespace drogon;

namespace cmd {
namespace http {

/**
 * HTTP Serve Command
 * Start the HTTP server
 */
class Serve {
private:
    std::shared_ptr<package::Logger> logger_;

    void bootstrapApplication(const package::EnvLoader& env) {
        // Configure Drogon logging - output to stdout/stderr only
        app().setLogPath("");  // Empty string disables file logging
        app().setLogLevel(trantor::Logger::kError);

        // Configure application
        std::string host = env.get("APP_HOST", "0.0.0.0");
        int port = env.getInt("APP_PORT", 8080);
        int threads = env.getInt("APP_THREADS", 16);
        
        app().setThreadNum(threads);
        app().addListener(host, port);
        logger_->info("Server will listen on " + host + ":" + std::to_string(port));

        // Initialize database
        auto database = std::make_shared<bootstrap::Database>(logger_);
        if (!database->initialize(env)) {
            logger_->error("Failed to initialize database - server cannot start");
            return;
        }

        // Initialize message loader
        auto msgLoader = std::make_shared<config::MessageLoader>(logger_, env.get("APP_DEFAULT_LANG", "en"));
        if (!msgLoader->load("config/msg.yaml")) {
            logger_->warning("Failed to load messages, using default messages");
        }
        
        // Set global message loader
        appctx::Response::msgLoader_ = msgLoader;

        // Initialize router
        auto router = std::make_shared<router::AppRouter>(logger_, database, msgLoader);
        router->initialize();
    }

public:
    Serve(std::shared_ptr<package::Logger> logger) : logger_(logger) {}

    int execute() {
        try {
            // Load .env file
            package::EnvLoader env;
            if (!env.load(".env")) {
                logger_->warning("Could not load .env file, using default values");
            }

            // Bootstrap application
            bootstrapApplication(env);

            // Log startup info
            Json::Value startupInfo;
            startupInfo["app_name"] = env.get("APP_NAME", "Drogon Boilerplate");
            startupInfo["version"] = env.get("APP_VERSION", "1.0.0");
            logger_->info("Starting server", startupInfo);

            // Run the application
            app().run();

            return 0;
        } catch (const std::exception& e) {
            logger_->error(std::string("Fatal error: ") + e.what());
            return 1;
        }
    }
};

} // namespace http
} // namespace cmd
