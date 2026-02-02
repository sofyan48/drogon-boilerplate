#pragma once

#include "../pkg/database/MysqlPool.h"
#include "../pkg/logger/Logger.h"
#include "../pkg/utils/EnvLoader.h"
#include <drogon/drogon.h>
#include <memory>
#include <optional>

using namespace drogon;
using namespace drogon::orm;

namespace bootstrap {

/**
 * Database Bootstrap
 * Initializes and manages database through package layer
 */
class Database {
private:
    std::shared_ptr<package::Logger> logger_;
    std::shared_ptr<package::database::MysqlPool> mysqlPool_;

public:
    Database(std::shared_ptr<package::Logger> logger)
        : logger_(logger) {
        mysqlPool_ = std::make_shared<package::database::MysqlPool>(logger);
    }

    /**
     * Initialize database from environment configuration
     */
    bool initialize(const package::EnvLoader& env) {
        logger_->info("Starting database bootstrap");
        
        bool success = mysqlPool_->initialize(env);
        
        if (!success) {
            logger_->error("Database initialization failed");
            return false;
        }
        
        // Test connection
        if (!mysqlPool_->testConnection()) {
            logger_->error("Database connection test failed - unable to connect to database");
            return false;
        }
        
        logger_->info("Database bootstrap completed successfully");
        return true;
    }

    /**
     * Get READ database client for SELECT queries
     * Use this for all read operations
     */
    std::optional<DbClientPtr> getReadClient() const {
        return mysqlPool_->getReadClient();
    }

    /**
     * Get WRITE database client for INSERT/UPDATE/DELETE queries
     * Use this for all write operations
     */
    std::optional<DbClientPtr> getWriteClient() const {
        return mysqlPool_->getWriteClient();
    }

    /**
     * Get database client from connection pool (deprecated)
     * Use getReadClient() or getWriteClient() instead
     */
    std::optional<DbClientPtr> getClient() const {
        return mysqlPool_->getClient();
    }

    /**
     * Check if database is connected
     */
    bool isConnected() const {
        return mysqlPool_->isConnected();
    }

    /**
     * Check if read/write split is enabled
     */
    bool hasReadWriteSplit() const {
        return mysqlPool_->hasReadWriteSplit();
    }

    /**
     * Get connection pool statistics
     */
    Json::Value getPoolStats() const {
        return mysqlPool_->getStats();
    }

    /**
     * Get read pool size
     */
    int getReadPoolSize() const {
        return mysqlPool_->getReadPoolSize();
    }

    /**
     * Get write pool size
     */
    int getWritePoolSize() const {
        return mysqlPool_->getWritePoolSize();
    }
};

} // namespace bootstrap
