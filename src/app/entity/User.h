#pragma once

#include <string>
#include <memory>
#include <drogon/orm/Field.h>

namespace entity {

/**
 * User Entity - Database Model
 * Represents user table structure in database
 */
class User {
private:
    int id_;
    std::string name_;
    std::string email_;
    std::string created_at_;
    std::string updated_at_;

public:
    User() : id_(0) {}
    
    User(int id, const std::string& name, const std::string& email)
        : id_(id), name_(name), email_(email) {}
    
    /**
     * Constructor from database row (for Fetch/FetchRow)
     * Automatically maps database columns to entity fields
     */
    User(const drogon::orm::Row& row) : id_(0) {
        if (row.size() > 0) {
            id_ = row["id"].as<int>();
            name_ = row["name"].as<std::string>();
            email_ = row["email"].as<std::string>();
            created_at_ = row["created_at"].as<std::string>();
            updated_at_ = row["updated_at"].as<std::string>();
        }
    }

    // Getters
    int getId() const { return id_; }
    std::string getName() const { return name_; }
    std::string getEmail() const { return email_; }
    std::string getCreatedAt() const { return created_at_; }
    std::string getUpdatedAt() const { return updated_at_; }

    // Setters
    void setId(int id) { id_ = id; }
    void setName(const std::string& name) { name_ = name; }
    void setEmail(const std::string& email) { email_ = email; }
    void setCreatedAt(const std::string& created_at) { created_at_ = created_at; }
    void setUpdatedAt(const std::string& updated_at) { updated_at_ = updated_at; }
};

using UserPtr = std::shared_ptr<User>;

} // namespace entity
