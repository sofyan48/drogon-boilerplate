#pragma once

#include "../../entity/User.h"
#include "../../appctx/Response.h"
#include "../../factory/UserFactory/Factory.h"
#include "../../../config/MessageLoader.h"
#include "../../../pkg/logger/Logger.h"
#include <memory>
#include <vector>
#include <optional>

namespace usecase {

/**
 * User Usecase
 * Handles user request processing and calls factory for business logic
 */
class UserUsecase {
private:
    std::shared_ptr<factory::UserFactory> userFactory_;
    std::shared_ptr<package::Logger> logger_;

public:
    UserUsecase(
        std::shared_ptr<factory::UserFactory> userFactory,
        std::shared_ptr<package::Logger> logger,
        std::shared_ptr<config::MessageLoader> msgLoader
    );

    /**
     * Get user by ID
     */
    appctx::Response getUser(int id);

    /**
     * Get all users
     */
    appctx::Response getAllUsers();

    /**
     * Create new user from JSON request
     */
    appctx::Response createUser(const Json::Value& jsonData);

    /**
     * Update existing user from JSON request
     */
    appctx::Response updateUser(int id, const Json::Value& jsonData);

    /**
     * Delete user
     */
    appctx::Response deleteUser(int id);
};

} // namespace usecase
