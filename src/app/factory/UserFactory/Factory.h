#pragma once

#include "../../entity/User.h"
#include "../../repository/user/UserRepository.h"
#include "../../../pkg/logger/Logger.h"
#include "../../../pkg/database/DatabaseHelper.h"
#include <drogon/drogon.h>
#include <memory>
#include <vector>
#include <optional>

using namespace drogon;
using namespace drogon::orm;

namespace factory {

/**
 * User Factory
 * Contains business logic for user operations
 */
class UserFactory {
private:
    std::shared_ptr<repository::UserRepository> userRepo_;
    std::shared_ptr<package::Logger> logger_;

public:
    UserFactory(
        std::shared_ptr<repository::UserRepository> userRepo,
        std::shared_ptr<package::Logger> logger
    );

    /**
     * Find user by ID
     */
    std::optional<entity::User> findUserById(int id);

    /**
     * Find all users
     */
    std::vector<entity::User> findAllUsers();

    /**
     * Create new user
     * Returns created user with database ID on success
     */
    std::optional<entity::User> createUser(const entity::User& user);

    /**
     * Update existing user
     * Returns updated user on success
     */
    std::optional<entity::User> updateUser(const entity::User& user);

    /**
     * Delete user
     */
    bool deleteUser(int id);
};

/**
 * Repository Factory
 * Creates repository instances with DatabaseHelper for automatic read/write splitting
 */
class RepositoryFactory {
private:
    std::shared_ptr<package::database::DatabaseHelper> dbHelper_;
    std::shared_ptr<package::Logger> logger_;

public:
    /**
     * Constructor with DatabaseHelper (preferred)
     * DatabaseHelper handles automatic read/write client selection
     */
    RepositoryFactory(
        std::shared_ptr<package::database::DatabaseHelper> dbHelper,
        std::shared_ptr<package::Logger> logger
    ) : dbHelper_(dbHelper), logger_(logger) {}

    /**
     * Create UserRepository with DatabaseHelper
     */
    std::shared_ptr<repository::UserRepository> createUserRepository() {
        return std::make_shared<repository::UserRepository>(dbHelper_, logger_);
    }
};

} // namespace factory
