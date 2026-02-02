#include "AppRouter.h"
#include "Http.h"
#include "../middleware/RequestLogger.h"
#include <chrono>

namespace router {

void AppRouter::initializeRequestLogger() {
    middleware::RequestLogger::setLogger(logger_);
    
    // Register as global pre-routing advice to capture start time
    drogon::app().registerPreRoutingAdvice(
        [](const HttpRequestPtr& req,
           AdviceCallback&& acb,
           AdviceChainCallback&& accb) {
            // Store request start time
            auto startTime = std::chrono::high_resolution_clock::now();
            req->attributes()->insert("request_start_time", startTime);
            // Continue to routing
            accb();
        }
    );
    
    // Register as global post-handling advice to log after response
    drogon::app().registerPostHandlingAdvice(
        [](const HttpRequestPtr& req, const HttpResponsePtr& resp) {
            if (middleware::RequestLogger::logger_) {
                // Calculate latency
                auto startTime = req->attributes()->get<std::chrono::high_resolution_clock::time_point>("request_start_time");
                auto endTime = std::chrono::high_resolution_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
                double latency = duration.count() / 1000000.0; // convert to seconds
                
                // Build log data matching kaj-address-srvc format
                Json::Value logData;
                logData["agent"] = req->getHeader("User-Agent");
                logData["file"] = __FILE__;
                logData["function"] = "PostHandlingAdvice";
                logData["latency"] = latency;
                logData["level"] = "info";
                logData["line"] = std::to_string(__LINE__);
                logData["message"] = "request";
                logData["method"] = req->getMethodString();
                logData["path"] = req->path();
                logData["referer"] = req->getHeader("Referer");
                logData["remote_addr"] = req->getPeerAddr().toIp();
                logData["status"] = resp->statusCode();
                logData["tag"] = "http-request";
                logData["time"] = trantor::Date::now().toCustomFormattedString("%Y-%m-%dT%H:%M:%S%z");
                
                middleware::RequestLogger::logger_->info("request", logData);
            }
        }
    );
}

void AppRouter::initialize() {
    auto http = std::make_shared<Http>(logger_, shared_from_this());
    http->registerRoutes();
}

} // namespace router
