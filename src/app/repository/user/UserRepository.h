#pragma once

#include "../../entity/User.h"
#include "../../../pkg/logger/Logger.h"
#include "../../../pkg/database/DatabaseHelper.h"
#include <drogon/drogon.h>
#include <memory>
#include <vector>
#include <optional>

using namespace drogon;
using namespace drogon::orm;

namespace repository {

/**
 * User Repository with MySQL implementation
 * Uses DatabaseHelper for automatic read/write splitting
 */
class UserRepository {
private:
    std::shared_ptr<package::database::DatabaseHelper> db_;
    std::shared_ptr<package::Logger> logger_;

public:
    /**
     * Constructor with DatabaseHelper (preferred)
     * @param db DatabaseHelper instance with auto read/write detection
     * @param logger Logger instance
     */
    UserRepository(
        std::shared_ptr<package::database::DatabaseHelper> db,
        std::shared_ptr<package::Logger> logger
    );

    /**
     * Find user by ID (uses READ client automatically)
     */
    std::optional<entity::User> findById(int id);
    
    /**
     * Find all users (uses READ client automatically)
     */
    std::vector<entity::User> findAll();
    
    /**
     * Create new user (uses WRITE client automatically)
     */
    std::optional<entity::User> create(const entity::User& user);
    
    /**
     * Update existing user (uses WRITE client automatically)
     */
    std::optional<entity::User> update(const entity::User& user);
    
    /**
     * Delete user by ID (uses WRITE client automatically)
     */
    bool deleteById(int id);
};

} // namespace repository
