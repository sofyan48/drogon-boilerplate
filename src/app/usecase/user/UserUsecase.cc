#include "UserUsecase.h"

namespace usecase {

UserUsecase::UserUsecase(
    std::shared_ptr<factory::UserFactory> userFactory,
    std::shared_ptr<package::Logger> logger,
    std::shared_ptr<config::MessageLoader> msgLoader
) : userFactory_(userFactory), logger_(logger) {
}

appctx::Response UserUsecase::getUser(int id) {
    // Request validation
    if (id <= 0) {
        logger_->warning("Invalid user ID: " + std::to_string(id));
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Invalid user ID"
        };
        resp.autoLoad();
        return resp;
    }
    
    // Call factory for business logic
    auto user = userFactory_->findUserById(id);
    
    if (!user.has_value()) {
        appctx::Response resp{
            .name = "DATA_NOT_FOUND"
        };
        resp.autoLoad();
        return resp;
    }
    
    // Build success response
    Json::Value data;
    data["id"] = user->getId();
    data["name"] = user->getName();
    data["email"] = user->getEmail();
    data["created_at"] = user->getCreatedAt();
    data["updated_at"] = user->getUpdatedAt();
    
    appctx::Response resp{
        .name = "SUCCESS",
        .data = data
    };
    resp.autoLoad();
    return resp;
}

appctx::Response UserUsecase::getAllUsers() {
    // Call factory for business logic
    auto users = userFactory_->findAllUsers();
    
    // Build response data
    Json::Value data(Json::arrayValue);
    for (const auto& user : users) {
        Json::Value userJson;
        userJson["id"] = user.getId();
        userJson["name"] = user.getName();
        userJson["email"] = user.getEmail();
        userJson["created_at"] = user.getCreatedAt();
        userJson["updated_at"] = user.getUpdatedAt();
        data.append(userJson);
    }
    
    appctx::Response resp{
        .name = "SUCCESS",
        .data = data
    };
    resp.autoLoad();
    return resp;
}

appctx::Response UserUsecase::createUser(const Json::Value& jsonData) {
    // Validate JSON structure
    if (jsonData.isNull() || !jsonData.isObject()) {
        logger_->warning("Invalid JSON body");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Invalid JSON body"
        };
        resp.autoLoad();
        return resp;
    }
    
    // Validate required fields exist
    if (!jsonData.isMember("name")) {
        logger_->warning("Field 'name' is required");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Field 'name' is required"
        };
        resp.autoLoad();
        return resp;
    }

    if (!jsonData.isMember("email")) {
        logger_->warning("Field 'email' is required");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Field 'email' is required"
        };
        resp.autoLoad();
        return resp;
    }

    std::string name = jsonData["name"].asString();
    std::string email = jsonData["email"].asString();
    
    // Validate name
    if (name.empty()) {
        logger_->warning("User name cannot be empty");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "User name cannot be empty"
        };
        resp.autoLoad();
        return resp;
    }

    if (name.length() < 2) {
        logger_->warning("User name too short");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Name must be at least 2 characters"
        };
        resp.autoLoad();
        return resp;
    }

    if (name.length() > 100) {
        logger_->warning("User name too long");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Name cannot exceed 100 characters"
        };
        resp.autoLoad();
        return resp;
    }

    // Validate email
    if (email.empty()) {
        logger_->warning("User email cannot be empty");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "User email cannot be empty"
        };
        resp.autoLoad();
        return resp;
    }

    // Email format validation
    if (email.find('@') == std::string::npos) {
        logger_->warning("Invalid email format: " + email);
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Invalid email format"
        };
        resp.autoLoad();
        return resp;
    }

    if (email.length() > 255) {
        logger_->warning("User email too long");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Email cannot exceed 255 characters"
        };
        resp.autoLoad();
        return resp;
    }

    // Create entity
    entity::User user;
    user.setName(name);
    user.setEmail(email);

    // Call factory for business logic
    auto createdUser = userFactory_->createUser(user);
    
    if (!createdUser.has_value()) {
        appctx::Response resp{
            .name = "UNPROCESSABLE_ENTITY"
        };
        resp.autoLoad();
        return resp;
    }
    
    // Return created user data
    Json::Value data;
    data["id"] = createdUser->getId();
    data["name"] = createdUser->getName();
    data["email"] = createdUser->getEmail();
    
    appctx::Response resp{
        .name = "CREATED",
        .data = data
    };
    resp.autoLoad();
    return resp;
}

appctx::Response UserUsecase::updateUser(int id, const Json::Value& jsonData) {
    // Request validation
    if (id <= 0) {
        logger_->warning("Invalid user ID");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Invalid user ID"
        };
        resp.autoLoad();
        return resp;
    }
    
    // Validate JSON structure
    if (jsonData.isNull() || !jsonData.isObject()) {
        logger_->warning("Invalid JSON body");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Invalid JSON body"
        };
        resp.autoLoad();
        return resp;
    }
    
    // At least one field must be provided
    if (!jsonData.isMember("name") && !jsonData.isMember("email")) {
        logger_->warning("No fields to update");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "At least one field (name or email) must be provided"
        };
        resp.autoLoad();
        return resp;
    }

    // Create entity
    entity::User user;
    user.setId(id);

    // Validate and set name if provided
    if (jsonData.isMember("name")) {
        std::string name = jsonData["name"].asString();
        
        if (name.empty()) {
            logger_->warning("User name cannot be empty");
            appctx::Response resp{
                .name = "VALIDATION_FAILURE",
                .message = "User name cannot be empty"
            };
            resp.autoLoad();
            return resp;
        }

        if (name.length() < 2) {
            logger_->warning("User name too short");
            appctx::Response resp{
                .name = "VALIDATION_FAILURE",
                .message = "Name must be at least 2 characters"
            };
            resp.autoLoad();
            return resp;
        }

        if (name.length() > 100) {
            logger_->warning("User name too long");
            appctx::Response resp{
                .name = "VALIDATION_FAILURE",
                .message = "Name cannot exceed 100 characters"
            };
            resp.autoLoad();
            return resp;
        }
        
        user.setName(name);
    }

    // Validate and set email if provided
    if (jsonData.isMember("email")) {
        std::string email = jsonData["email"].asString();
        
        if (email.empty()) {
            logger_->warning("User email cannot be empty");
            appctx::Response resp{
                .name = "VALIDATION_FAILURE",
                .message = "User email cannot be empty"
            };
            resp.autoLoad();
            return resp;
        }

        // Email format validation
        if (email.find('@') == std::string::npos) {
            logger_->warning("Invalid email format");
            appctx::Response resp{
                .name = "VALIDATION_FAILURE",
                .message = "Invalid email format"
            };
            resp.autoLoad();
            return resp;
        }

        if (email.length() > 255) {
            logger_->warning("User email too long");
            appctx::Response resp{
                .name = "VALIDATION_FAILURE",
                .message = "Email cannot exceed 255 characters"
            };
            resp.autoLoad();
            return resp;
        }
        
        user.setEmail(email);
    }

    // Call factory for business logic
    auto updatedUser = userFactory_->updateUser(user);
    
    if (!updatedUser.has_value()) {
        appctx::Response resp{
            .name = "DATA_NOT_FOUND"
        };
        resp.autoLoad();
        return resp;
    }
    
    // Return updated user data
    Json::Value data;
    data["id"] = updatedUser->getId();
    data["name"] = updatedUser->getName();
    data["email"] = updatedUser->getEmail();
    data["created_at"] = updatedUser->getCreatedAt();
    data["updated_at"] = updatedUser->getUpdatedAt();
    
    appctx::Response resp{
        .name = "SUCCESS",
        .data = data
    };
    resp.autoLoad();
    return resp;
}

appctx::Response UserUsecase::deleteUser(int id) {
    // Request validation
    if (id <= 0) {
        logger_->warning("Invalid user ID for deletion");
        appctx::Response resp{
            .name = "VALIDATION_FAILURE",
            .message = "Invalid user ID"
        };
        resp.autoLoad();
        return resp;
    }

    // Call factory for business logic
    bool success = userFactory_->deleteUser(id);
    
    if (!success) {
        appctx::Response resp{
            .name = "DATA_NOT_FOUND"
        };
        resp.autoLoad();
        return resp;
    }
    
    appctx::Response resp{
        .name = "SUCCESS"
    };
    resp.autoLoad();
    return resp;
}

} // namespace usecase
