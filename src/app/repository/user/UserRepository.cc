#include "UserRepository.h"

namespace repository {

/**
 * Constructor with DatabaseHelper
 */
UserRepository::UserRepository(
    std::shared_ptr<package::database::DatabaseHelper> db,
    std::shared_ptr<package::Logger> logger
) : db_(db), logger_(logger) {
    Json::Value info;
    info["repository"] = "UserRepository";
    info["read_write_split"] = db->hasReadWriteSplit();
    logger_->info("UserRepository initialized with DatabaseHelper", info);
}

std::optional<entity::User> UserRepository::findById(int id) {
    try {
        Json::Value logData;
        logData["id"] = id;
        logger_->info("Repository: Finding user by id", logData);
        
        // FetchRow automatically uses READ client and maps to entity
        auto userFuture = db_->FetchRow<entity::User>(
            "SELECT id, name, email, created_at, updated_at FROM users WHERE id = ?",
            id
        );
        
        auto userOpt = userFuture.get();

        if (userOpt.has_value()) {
            logger_->info("Repository: User found", logData);
            return userOpt;
        } else {
            logger_->info("Repository: User not found", logData);
            return std::nullopt;
        }
    } catch (const std::exception& e) {
        Json::Value errorData;
        errorData["id"] = id;
        errorData["error"] = e.what();
        logger_->error("Repository: Database error in findById", errorData);
        return std::nullopt;
    }
}

std::vector<entity::User> UserRepository::findAll() {
    try {
        logger_->info("Repository: Finding all users");
        
        // Fetch automatically uses READ client and maps to entity vector
        auto usersFuture = db_->Fetch<entity::User>(
            "SELECT id, name, email, created_at, updated_at FROM users ORDER BY created_at DESC"
        );
        
        auto users = usersFuture.get();

        Json::Value logData;
        logData["count"] = (int)users.size();
        logger_->info("Repository: Found users", logData);
        
        return users;
    } catch (const std::exception& e) {
        Json::Value errorData;
        errorData["error"] = e.what();
        logger_->error("Repository: Database error in findAll", errorData);
        return std::vector<entity::User>();
    }
}

std::optional<entity::User> UserRepository::create(const entity::User& user) {
    try {
        Json::Value logData;
        logData["email"] = user.getEmail();
        logData["name"] = user.getName();
        logger_->info("Repository: Creating user", logData);
        
        // Exec automatically uses WRITE client
        auto resultFuture = db_->Exec(
            "INSERT INTO users (name, email, created_at, updated_at) VALUES (?, ?, NOW(), NOW())",
            user.getName(),
            user.getEmail()
        );
        
        auto result = resultFuture.get();
        
        // Get the inserted ID
        auto insertId = result.insertId();
        
        Json::Value successData;
        successData["id"] = (int)insertId;
        successData["email"] = user.getEmail();
        logger_->info("Repository: User created successfully", successData);
        
        // Return the created user with ID
        entity::User createdUser = user;
        createdUser.setId(static_cast<int>(insertId));
        
        return createdUser;
    } catch (const std::exception& e) {
        Json::Value errorData;
        errorData["email"] = user.getEmail();
        errorData["error"] = e.what();
        logger_->error("Repository: Database error in create", errorData);
        return std::nullopt;
    }
}

std::optional<entity::User> UserRepository::update(const entity::User& user) {
    try {
        Json::Value logData;
        logData["id"] = user.getId();
        logData["email"] = user.getEmail();
        logger_->info("Repository: Updating user", logData);
        
        // Exec automatically uses WRITE client
        auto resultFuture = db_->Exec(
            "UPDATE users SET name = ?, email = ?, updated_at = NOW() WHERE id = ?",
            user.getName(),
            user.getEmail(),
            user.getId()
        );
        
        auto result = resultFuture.get();
        
        if (result.affectedRows() == 0) {
            logger_->info("Repository: No user found to update", logData);
            return std::nullopt;
        }
        
        logger_->info("Repository: User updated successfully", logData);
        
        // Fetch and return updated user with timestamps
        return findById(user.getId());
    } catch (const std::exception& e) {
        Json::Value errorData;
        errorData["id"] = user.getId();
        errorData["error"] = e.what();
        logger_->error("Repository: Database error in update", errorData);
        return std::nullopt;
    }
}

bool UserRepository::deleteById(int id) {
    try {
        Json::Value logData;
        logData["id"] = id;
        logger_->info("Repository: Deleting user", logData);
        
        // Exec automatically uses WRITE client
        auto resultFuture = db_->Exec(
            "DELETE FROM users WHERE id = ?",
            id
        );
        
        auto result = resultFuture.get();
        
        bool deleted = result.affectedRows() > 0;
        
        if (deleted) {
            logger_->info("Repository: User deleted successfully", logData);
        } else {
            logger_->info("Repository: No user found to delete", logData);
        }
        
        return deleted;
    } catch (const std::exception& e) {
        Json::Value errorData;
        errorData["id"] = id;
        errorData["error"] = e.what();
        logger_->error("Repository: Database error in deleteById", errorData);
        return false;
    }
}

} // namespace repository
