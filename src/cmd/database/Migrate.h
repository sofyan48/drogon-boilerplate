#pragma once

#include "../../pkg/logger/Logger.h"
#include "../../pkg/utils/EnvLoader.h"
#include "../../pkg/database/MigrationManager.h"
#include <drogon/drogon.h>
#include <memory>
#include <string>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;
using namespace drogon;
using namespace drogon::orm;

namespace cmd {
namespace database {

/**
 * Database Migration Command
 * Handles database migrations similar to goose
 */
class Migrate {
private:
    std::shared_ptr<package::Logger> logger_;

    /**
     * Generate timestamp for migration filename
     */
    std::string generateTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&in_time_t), "%Y%m%d%H%M%S");
        return ss.str();
    }

    /**
     * Sanitize migration name (remove special chars, convert spaces to underscores)
     */
    std::string sanitizeName(const std::string& name) {
        std::string result;
        for (char c : name) {
            if (std::isalnum(c)) {
                result += std::tolower(c);
            } else if (c == ' ' || c == '-') {
                result += '_';
            }
        }
        return result;
    }

    /**
     * Create dedicated database client for migrations
     */
    DbClientPtr createMigrationDbClient(const package::EnvLoader& env) {
        // Get migration-specific database config (fallback to regular DB config)
        std::string host = env.get("DB_MIGRATION_HOST", env.get("DB_HOST", "localhost"));
        int port = env.getInt("DB_MIGRATION_PORT", env.getInt("DB_PORT", 3306));
        std::string dbName = env.get("DB_MIGRATION_NAME", env.get("DB_NAME", "drogon_db"));
        std::string user = env.get("DB_MIGRATION_USER", env.get("DB_USER", "root"));
        std::string password = env.get("DB_MIGRATION_PASSWORD", env.get("DB_PASSWORD", ""));
        std::string charset = env.get("DB_MIGRATION_CHARSET", env.get("DB_CHARSET", "utf8mb4"));

        // Build connection string
        std::string connStr = "host=" + host + 
                             " port=" + std::to_string(port) + 
                             " dbname=" + dbName + 
                             " user=" + user + 
                             " password=" + password + 
                             " charset=" + charset + 
                             " client_encoding=utf8";

        logger_->info("Creating migration database connection");
        logger_->info("Migration DB: " + user + "@" + host + ":" + std::to_string(port) + "/" + dbName);

        try {
            // Create dedicated MySQL client for migrations
            auto dbClient = DbClient::newMysqlClient(connStr, 1);
            
            // Test connection
            auto result = dbClient->execSqlSync("SELECT 1");
            logger_->info("Migration database connection established");
            
            return dbClient;
        } catch (const DrogonDbException& e) {
            logger_->error("Failed to connect to migration database: " + std::string(e.base().what()));
            throw;
        }
    }

public:
    Migrate(std::shared_ptr<package::Logger> logger) 
        : logger_(logger) {}

    /**
     * Create a new migration file
     */
    int createMigration(const std::string& name) {
        try {
            // Load environment
            package::EnvLoader env;
            if (!env.load(".env")) {
                logger_->warning("Could not load .env file, using default values");
            }

            std::string migrationsPath = env.get("MIGRATIONS_PATH", "./migrations");
            
            // Ensure migrations directory exists
            if (!fs::exists(migrationsPath)) {
                fs::create_directories(migrationsPath);
                logger_->info("Created migrations directory: " + migrationsPath);
            }

            // Generate filename
            std::string timestamp = generateTimestamp();
            std::string sanitizedName = sanitizeName(name);
            std::string filename = timestamp + "_" + sanitizedName + ".sql";
            std::string filepath = migrationsPath + "/" + filename;

            // Check if file exists
            if (fs::exists(filepath)) {
                logger_->error("Migration file already exists: " + filepath);
                return 1;
            }

            // Create migration file with template
            std::ofstream file(filepath);
            if (!file.is_open()) {
                logger_->error("Failed to create migration file: " + filepath);
                return 1;
            }

            file << "-- +goose Up\n";
            file << "-- SQL in this section is executed when the migration is applied.\n";
            file << "\n";
            file << "\n";
            file << "-- +goose Down\n";
            file << "-- SQL in this section is executed when the migration is rolled back.\n";
            file << "\n";

            file.close();

            logger_->info("Created migration file: " + filename);
            std::cout << "\n";
            std::cout << "Migration file created: " << filepath << "\n";
            std::cout << "\n";
            std::cout << "Next steps:\n";
            std::cout << "1. Edit the file and add your SQL statements\n";
            std::cout << "2. Run: ./drogon_boilerplate db:migrate up\n";
            std::cout << "\n";

            return 0;
        } catch (const std::exception& e) {
            logger_->error("Failed to create migration: " + std::string(e.what()));
            return 1;
        }
    }

    /**
     * Execute migration command
     * @param action: up, down, status, reset
     */
    int execute(const std::string& action) {
        try {
            // Load environment
            package::EnvLoader env;
            if (!env.load(".env")) {
                logger_->warning("Could not load .env file, using default values");
            }

            // Create dedicated migration database client (separate from HTTP service)
            DbClientPtr dbClient;
            try {
                dbClient = createMigrationDbClient(env);
            } catch (const std::exception& e) {
                logger_->error("Failed to create migration database connection");
                return 1;
            }

            // Initialize migration manager
            std::string migrationsPath = env.get("MIGRATIONS_PATH", "./migrations");
            auto migrationManager = std::make_shared<package::database::MigrationManager>(
                logger_, dbClient, migrationsPath
            );

            if (!migrationManager->initialize()) {
                logger_->error("Failed to initialize migration manager");
                return 1;
            }

            // Execute action
            if (action == "up") {
                logger_->info("Running migrations up...");
                if (migrationManager->up()) {
                    logger_->info("Migrations completed successfully");
                    return 0;
                } else {
                    logger_->error("Migration up failed");
                    return 1;
                }
            } 
            else if (action == "down") {
                logger_->info("Rolling back last migration...");
                if (migrationManager->down()) {
                    logger_->info("Rollback completed successfully");
                    return 0;
                } else {
                    logger_->error("Migration down failed");
                    return 1;
                }
            }
            else if (action == "status") {
                auto status = migrationManager->getStatus();
                std::cout << "\n=== Migration Status ===\n";
                std::cout << "Current Version: " << status["current_version"].asInt64() << "\n";
                std::cout << "Total Migrations: " << status["total_migrations"].asInt() << "\n\n";
                
                std::cout << "Migrations:\n";
                for (const auto& mig : status["migrations"]) {
                    std::string applied = mig["applied"].asBool() ? "✓" : " ";
                    std::cout << "[" << applied << "] " 
                             << mig["version"].asInt64() << " - " 
                             << mig["name"].asString() << "\n";
                }
                std::cout << "\n";
                return 0;
            }
            else if (action == "reset") {
                logger_->info("Resetting all migrations...");
                if (migrationManager->reset()) {
                    logger_->info("Reset completed successfully");
                    return 0;
                } else {
                    logger_->error("Migration reset failed");
                    return 1;
                }
            }
            else {
                logger_->error("Unknown migration action: " + action);
                std::cerr << "Available actions: up, down, status, reset, create\n";
                return 1;
            }

        } catch (const std::exception& e) {
            logger_->error("Migration command failed: " + std::string(e.what()));
            return 1;
        }
    }
};

} // namespace database
} // namespace cmd
