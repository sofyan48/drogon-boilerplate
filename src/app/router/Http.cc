#include "Http.h"
#include "AppRouter.h"
#include "../presentations/Request.h"
#include "../presentations/Response.h"
#include "../usecase/user/UserUsecase.h"
#include "../usecase/health/HealthUsecase.h"
#include "../factory/UserFactory/Factory.h"
#include "../entity/User.h"

namespace router {

void Http::registerRoutes() {
    // Health check endpoint
    auto healthUsecase = std::make_shared<usecase::HealthUsecase>(
        appRouter_->getLogger(),
        appRouter_->getMessageLoader()
    );

    app().registerHandler(
        "/in/health",
        [healthUsecase](const HttpRequestPtr& req,
              std::function<void(const HttpResponsePtr&)>&& callback) {
            callback(healthUsecase->checkHealth().toHttpResponse());
        },
        {Get}
    );

    // User routes (only if database is available)
    if (appRouter_->hasDatabaseSupport()) {
        auto repoFactory = appRouter_->getRepositoryFactory();
        auto userRepo = repoFactory->createUserRepository();
        
        // Create factory for business logic
        auto userFactory = std::make_shared<factory::UserFactory>(
            userRepo,
            appRouter_->getLogger()
        );
        
        // Create usecase (handles request and returns response)
        auto userUsecase = std::make_shared<usecase::UserUsecase>(
            userFactory,
            appRouter_->getLogger(),
            appRouter_->getMessageLoader()
        );

        // GET /api/users/:id
        app().registerHandler(
            "/api/users/{id}",
            [userUsecase](const HttpRequestPtr& req,
                         std::function<void(const HttpResponsePtr&)>&& callback,
                         const std::string& idStr) {
                callback(userUsecase->getUser(std::stoi(idStr)).toHttpResponse());
            },
            {Get}
        );

        // GET /api/users
        app().registerHandler(
            "/api/users",
            [userUsecase](const HttpRequestPtr& req,
                         std::function<void(const HttpResponsePtr&)>&& callback) {
                callback(userUsecase->getAllUsers().toHttpResponse());
            },
            {Get}
        );

        // POST /api/users
        app().registerHandler(
            "/api/users",
            [userUsecase](const HttpRequestPtr& req,
                         std::function<void(const HttpResponsePtr&)>&& callback) {
                auto jsonPtr = req->getJsonObject();
                callback(userUsecase->createUser(jsonPtr ? *jsonPtr : Json::Value::null).toHttpResponse());
            },
            {Post}
        );

        // PUT /api/users/:id
        app().registerHandler(
            "/api/users/{id}",
            [userUsecase](const HttpRequestPtr& req,
                         std::function<void(const HttpResponsePtr&)>&& callback,
                         const std::string& idStr) {
                auto jsonPtr = req->getJsonObject();
                callback(userUsecase->updateUser(std::stoi(idStr), jsonPtr ? *jsonPtr : Json::Value::null).toHttpResponse());
            },
            {Put}
        );

        // DELETE /api/users/:id
        app().registerHandler(
            "/api/users/{id}",
            [userUsecase](const HttpRequestPtr& req,
                         std::function<void(const HttpResponsePtr&)>&& callback,
                         const std::string& idStr) {
                callback(userUsecase->deleteUser(std::stoi(idStr)).toHttpResponse());
            },
            {Delete}
        );
    }
}

} // namespace router
