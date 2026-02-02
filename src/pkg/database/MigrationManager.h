#pragma once

#include "../logger/Logger.h"
#include <drogon/orm/DbClient.h>
#include <filesystem>
#include <vector>
#include <string>
#include <regex>
#include <fstream>
#include <algorithm>

namespace fs = std::filesystem;
using namespace drogon::orm;

namespace package {
namespace database {

struct Migration {
    int64_t version;
    std::string name;
    std::string upSQL;
    std::string downSQL;
    std::string filepath;
    
    bool operator<(const Migration& other) const {
        return version < other.version;
    }
};

/**
 * Migration Manager
 * Handles database migrations similar to goose
 */
class MigrationManager {
private:
    std::shared_ptr<package::Logger> logger_;
    DbClientPtr dbClient_;
    std::string migrationsPath_;
    std::vector<Migration> migrations_;

    /**
     * Ensure migration table exists
     */
    void ensureMigrationTable() {
        std::string createTableSQL = R"(
            CREATE TABLE IF NOT EXISTS goose_db_version (
                id INT AUTO_INCREMENT PRIMARY KEY,
                version_id BIGINT NOT NULL,
                is_applied BOOLEAN NOT NULL DEFAULT TRUE,
                tstamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                UNIQUE KEY version_id_unique (version_id)
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
        )";
        
        try {
            auto result = dbClient_->execSqlSync(createTableSQL);
            logger_->info("Migration table ensured");
        } catch (const DrogonDbException& e) {
            logger_->error("Failed to create migration table: " + std::string(e.base().what()));
            throw;
        }
    }

    /**
     * Get current version from database
     */
    int64_t getCurrentVersion() {
        try {
            std::string query = "SELECT MAX(version_id) as version FROM goose_db_version WHERE is_applied = TRUE";
            auto result = dbClient_->execSqlSync(query);
            
            if (result.size() > 0 && !result[0]["version"].isNull()) {
                return result[0]["version"].as<int64_t>();
            }
            return 0;
        } catch (const DrogonDbException& e) {
            logger_->warning("Could not get current version: " + std::string(e.base().what()));
            return 0;
        }
    }

    /**
     * Record migration in database
     */
    void recordMigration(int64_t version, bool isApplied) {
        try {
            if (isApplied) {
                std::string insertSQL = "INSERT INTO goose_db_version (version_id, is_applied) VALUES (?, TRUE)";
                dbClient_->execSqlSync(insertSQL, version);
            } else {
                std::string deleteSQL = "DELETE FROM goose_db_version WHERE version_id = ?";
                dbClient_->execSqlSync(deleteSQL, version);
            }
        } catch (const DrogonDbException& e) {
            logger_->error("Failed to record migration: " + std::string(e.base().what()));
            throw;
        }
    }

    /**
     * Parse migration file
     */
    Migration parseMigrationFile(const fs::path& filepath) {
        Migration mig;
        mig.filepath = filepath.string();
        
        // Parse filename: YYYYMMDDHHMMSS_name.sql
        std::string filename = filepath.stem().string();
        std::regex pattern(R"(^(\d+)_(.+)$)");
        std::smatch matches;
        
        if (!std::regex_match(filename, matches, pattern)) {
            throw std::runtime_error("Invalid migration filename: " + filename);
        }
        
        mig.version = std::stoll(matches[1].str());
        mig.name = matches[2].str();
        
        // Read file content
        std::ifstream file(filepath);
        if (!file.is_open()) {
            throw std::runtime_error("Cannot open migration file: " + filepath.string());
        }
        
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        file.close();
        
        // Find markers using simple string search (more reliable than regex)
        size_t upMarkerPos = content.find("-- +goose Up");
        size_t downMarkerPos = content.find("-- +goose Down");
        
        if (upMarkerPos != std::string::npos) {
            // Find start of SQL (after the marker line)
            size_t upStart = content.find('\n', upMarkerPos);
            if (upStart != std::string::npos) {
                upStart++; // Skip the newline
                
                // Find end (either -- +goose Down or end of file)
                size_t upEnd = downMarkerPos != std::string::npos ? downMarkerPos : content.length();
                
                mig.upSQL = content.substr(upStart, upEnd - upStart);
                
                // Trim whitespace
                size_t firstNonSpace = mig.upSQL.find_first_not_of(" \n\r\t");
                size_t lastNonSpace = mig.upSQL.find_last_not_of(" \n\r\t");
                if (firstNonSpace != std::string::npos && lastNonSpace != std::string::npos) {
                    mig.upSQL = mig.upSQL.substr(firstNonSpace, lastNonSpace - firstNonSpace + 1);
                }
            }
        }
        
        if (downMarkerPos != std::string::npos) {
            // Find start of SQL (after the marker line)
            size_t downStart = content.find('\n', downMarkerPos);
            if (downStart != std::string::npos) {
                downStart++; // Skip the newline
                
                mig.downSQL = content.substr(downStart);
                
                // Trim whitespace
                size_t firstNonSpace = mig.downSQL.find_first_not_of(" \n\r\t");
                size_t lastNonSpace = mig.downSQL.find_last_not_of(" \n\r\t");
                if (firstNonSpace != std::string::npos && lastNonSpace != std::string::npos) {
                    mig.downSQL = mig.downSQL.substr(firstNonSpace, lastNonSpace - firstNonSpace + 1);
                }
            }
        }
        
        return mig;
    }

    /**
     * Load all migration files
     */
    void loadMigrations() {
        migrations_.clear();
        
        if (!fs::exists(migrationsPath_)) {
            logger_->warning("Migrations directory does not exist: " + migrationsPath_);
            return;
        }
        
        for (const auto& entry : fs::directory_iterator(migrationsPath_)) {
            if (entry.is_regular_file() && entry.path().extension() == ".sql") {
                try {
                    auto migration = parseMigrationFile(entry.path());
                    migrations_.push_back(migration);
                } catch (const std::exception& e) {
                    logger_->warning("Skipping invalid migration file " + 
                                   entry.path().string() + ": " + e.what());
                }
            }
        }
        
        // Sort by version
        std::sort(migrations_.begin(), migrations_.end());
        
        logger_->info("Loaded " + std::to_string(migrations_.size()) + " migration files");
    }

    /**
     * Execute SQL statements
     */
    void executeSQLStatements(const std::string& sql) {
        if (sql.empty()) {
            return;
        }
        
        // Split by semicolon (simple approach)
        std::vector<std::string> statements;
        std::string current;
        
        for (char c : sql) {
            current += c;
            if (c == ';') {
                // Trim and check if not empty
                std::string stmt = current;
                stmt.erase(0, stmt.find_first_not_of(" \n\r\t"));
                stmt.erase(stmt.find_last_not_of(" \n\r\t") + 1);
                
                if (!stmt.empty() && stmt != ";") {
                    statements.push_back(stmt);
                }
                current.clear();
            }
        }
        
        // Don't forget the last statement if no semicolon
        if (!current.empty()) {
            std::string stmt = current;
            stmt.erase(0, stmt.find_first_not_of(" \n\r\t"));
            stmt.erase(stmt.find_last_not_of(" \n\r\t") + 1);
            if (!stmt.empty()) {
                statements.push_back(stmt);
            }
        }
        
        // Execute each statement
        for (const auto& stmt : statements) {
            try {
                dbClient_->execSqlSync(stmt);
            } catch (const DrogonDbException& e) {
                logger_->error("SQL execution failed: " + stmt);
                logger_->error("Error: " + std::string(e.base().what()));
                throw;
            }
        }
    }

public:
    MigrationManager(std::shared_ptr<package::Logger> logger, 
                    DbClientPtr dbClient,
                    const std::string& migrationsPath = "./migrations")
        : logger_(logger), dbClient_(dbClient), migrationsPath_(migrationsPath) {
    }

    /**
     * Initialize migration system
     */
    bool initialize() {
        try {
            ensureMigrationTable();
            loadMigrations();
            return true;
        } catch (const std::exception& e) {
            logger_->error("Migration initialization failed: " + std::string(e.what()));
            return false;
        }
    }

    /**
     * Get migration status
     */
    Json::Value getStatus() {
        Json::Value status;
        int64_t currentVersion = getCurrentVersion();
        
        status["current_version"] = (Json::Int64)currentVersion;
        status["total_migrations"] = (int)migrations_.size();
        
        Json::Value migrationsJson(Json::arrayValue);
        for (const auto& mig : migrations_) {
            Json::Value migJson;
            migJson["version"] = (Json::Int64)mig.version;
            migJson["name"] = mig.name;
            migJson["applied"] = (mig.version <= currentVersion);
            migrationsJson.append(migJson);
        }
        status["migrations"] = migrationsJson;
        
        return status;
    }

    /**
     * Migrate up - apply all pending migrations
     */
    bool up() {
        try {
            int64_t currentVersion = getCurrentVersion();
            logger_->info("Current version: " + std::to_string(currentVersion));
            
            int applied = 0;
            for (const auto& mig : migrations_) {
                if (mig.version > currentVersion) {
                    logger_->info("Applying migration " + std::to_string(mig.version) + ": " + mig.name);
                    
                    // Execute up SQL
                    executeSQLStatements(mig.upSQL);
                    
                    // Record migration
                    recordMigration(mig.version, true);
                    
                    logger_->info("✓ Applied migration " + std::to_string(mig.version));
                    applied++;
                }
            }
            
            if (applied == 0) {
                logger_->info("No pending migrations to apply");
            } else {
                logger_->info("Successfully applied " + std::to_string(applied) + " migration(s)");
            }
            
            return true;
        } catch (const std::exception& e) {
            logger_->error("Migration up failed: " + std::string(e.what()));
            return false;
        }
    }

    /**
     * Migrate down - rollback one migration
     */
    bool down() {
        try {
            int64_t currentVersion = getCurrentVersion();
            
            if (currentVersion == 0) {
                logger_->info("No migrations to rollback");
                return true;
            }
            
            // Find the migration to rollback
            Migration* targetMigration = nullptr;
            for (auto& mig : migrations_) {
                if (mig.version == currentVersion) {
                    targetMigration = &mig;
                    break;
                }
            }
            
            if (!targetMigration) {
                logger_->error("Migration version " + std::to_string(currentVersion) + " not found");
                return false;
            }
            
            logger_->info("Rolling back migration " + std::to_string(targetMigration->version) + ": " + targetMigration->name);
            
            // Execute down SQL
            executeSQLStatements(targetMigration->downSQL);
            
            // Remove migration record
            recordMigration(targetMigration->version, false);
            
            logger_->info("✓ Rolled back migration " + std::to_string(targetMigration->version));
            
            return true;
        } catch (const std::exception& e) {
            logger_->error("Migration down failed: " + std::string(e.what()));
            return false;
        }
    }

    /**
     * Reset - rollback all migrations
     */
    bool reset() {
        int64_t currentVersion = getCurrentVersion();
        int rolledBack = 0;
        
        while (currentVersion > 0) {
            if (!down()) {
                logger_->error("Reset failed at version " + std::to_string(currentVersion));
                return false;
            }
            rolledBack++;
            currentVersion = getCurrentVersion();
        }
        
        if (rolledBack > 0) {
            logger_->info("Successfully rolled back " + std::to_string(rolledBack) + " migration(s)");
        } else {
            logger_->info("No migrations to reset");
        }
        
        return true;
    }
};

} // namespace database
} // namespace package
