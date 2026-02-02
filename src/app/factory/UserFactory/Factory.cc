#include "Factory.h"

namespace factory {

UserFactory::UserFactory(
    std::shared_ptr<repository::UserRepository> userRepo,
    std::shared_ptr<package::Logger> logger
) : userRepo_(userRepo), logger_(logger) {
    logger_->info("UserFactory initialized");
}

std::optional<entity::User> UserFactory::findUserById(int id) {
    Json::Value logData;
    logData["id"] = id;
    logger_->info("Factory: Finding user by id", logData);
    
    // Business logic
    auto user = userRepo_->findById(id);
    
    if (user.has_value()) {
        logger_->info("Factory: User found", logData);
    } else {
        logger_->warning("Factory: User not found", logData);
    }
    
    return user;
}

std::vector<entity::User> UserFactory::findAllUsers() {
    logger_->info("Factory: Finding all users");
    
    // Business logic
    auto users = userRepo_->findAll();
    
    Json::Value logData;
    logData["count"] = (int)users.size();
    logger_->info("Factory: Found users", logData);
    
    return users;
}

std::optional<entity::User> UserFactory::createUser(const entity::User& user) {
    Json::Value logData;
    logData["email"] = user.getEmail();
    logData["name"] = user.getName();
    logger_->info("Factory: Creating user", logData);
    
    // Additional business logic can be added here
    // For example: password hashing, validation, etc.
    
    auto createdUser = userRepo_->create(user);
    
    if (createdUser.has_value()) {
        Json::Value successData;
        successData["id"] = createdUser->getId();
        successData["email"] = createdUser->getEmail();
        logger_->info("Factory: User created successfully", successData);
    } else {
        logger_->error("Factory: Failed to create user", logData);
    }
    
    return createdUser;
}

std::optional<entity::User> UserFactory::updateUser(const entity::User& user) {
    Json::Value logData;
    logData["id"] = user.getId();
    logData["email"] = user.getEmail();
    logger_->info("Factory: Updating user", logData);
    
    // Business logic: Check if user exists
    auto existingUser = userRepo_->findById(user.getId());
    if (!existingUser.has_value()) {
        logger_->warning("Factory: User not found for update", logData);
        return std::nullopt;
    }
    
    // Additional business logic can be added here
    
    auto updatedUser = userRepo_->update(user);
    
    if (updatedUser.has_value()) {
        logger_->info("Factory: User updated successfully", logData);
    } else {
        logger_->error("Factory: Failed to update user", logData);
    }
    
    return updatedUser;
}

bool UserFactory::deleteUser(int id) {
    Json::Value logData;
    logData["id"] = id;
    logger_->info("Factory: Deleting user", logData);
    
    // Business logic: Check if user exists
    auto existingUser = userRepo_->findById(id);
    if (!existingUser.has_value()) {
        logger_->warning("Factory: User not found for deletion", logData);
        return false;
    }
    
    // Additional business logic can be added here
    // For example: check if user has related data, soft delete, etc.
    
    bool result = userRepo_->deleteById(id);
    
    if (result) {
        logger_->info("Factory: User deleted successfully", logData);
    } else {
        logger_->error("Factory: Failed to delete user", logData);
    }
    
    return result;
}

} // namespace factory
