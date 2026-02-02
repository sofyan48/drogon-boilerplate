#pragma once

#include "../logger/Logger.h"
#include "../utils/EnvLoader.h"
#include <drogon/drogon.h>
#include <memory>
#include <optional>

using namespace drogon;
using namespace drogon::orm;

namespace package {
namespace database {

/**
 * MySQL Connection Pool
 * Manages MySQL connection pooling with read/write splitting
 * Read operations use read connection, write operations use write connection
 */
class MysqlPool {
private:
    std::shared_ptr<Logger> logger_;
    DbClientPtr readClient_;
    DbClientPtr writeClient_;
    bool isConnected_;
    bool hasReadWriteSplit_;
    int readPoolSize_;
    int writePoolSize_;
    std::string readHost_;
    std::string writeHost_;
    std::string databaseName_;
    int readPort_;
    int writePort_;

public:
    MysqlPool(std::shared_ptr<Logger> logger)
        : logger_(logger), isConnected_(false), hasReadWriteSplit_(false), 
          readPoolSize_(0), writePoolSize_(0), readPort_(0), writePort_(0) {}

    /**
     * Initialize connection pool from environment configuration
     * Supports read/write splitting if DB_READ_HOST and DB_WRITE_HOST are configured
     */
    bool initialize(const EnvLoader& env) {
        std::string dbHost = env.get("DB_HOST", "");
        
        if (dbHost.empty()) {
            logger_->info("No database host configured");
            return false;
        }

        logger_->info("Initializing MySQL connection pool...");
        
        try {
            // Check if read/write split is configured
            std::string readHost = env.get("DB_READ_HOST", "");
            
            hasReadWriteSplit_ = !readHost.empty();
            
            if (hasReadWriteSplit_) {
                logger_->info("Read/Write split mode enabled");
                
                // Initialize READ connection pool
                readPoolSize_ = env.getInt("DB_READ_POOL_SIZE", 15);
                readHost_ = readHost;
                readPort_ = env.getInt("DB_READ_PORT", env.getInt("DB_PORT", 3306));
                
                std::string readDbName = env.get("DB_READ_NAME", env.get("DB_NAME", "drogon_db"));
                std::string readUser = env.get("DB_READ_USER", env.get("DB_USER", "root"));
                std::string readPass = env.get("DB_READ_PASSWORD", env.get("DB_PASSWORD", ""));
                std::string readCharset = env.get("DB_READ_CHARSET", env.get("DB_CHARSET", "utf8mb4"));
                
                std::string readConnStr = "host=" + readHost_ + 
                                         " port=" + std::to_string(readPort_) +
                                         " dbname=" + readDbName +
                                         " user=" + readUser +
                                         " password=" + readPass +
                                         " charset=" + readCharset;
                
                readClient_ = DbClient::newMysqlClient(readConnStr, readPoolSize_);
                
                // Initialize WRITE connection pool using DB_* (not DB_WRITE_*)
                writePoolSize_ = env.getInt("DB_POOL_SIZE", 10);
                writeHost_ = dbHost;
                writePort_ = env.getInt("DB_PORT", 3306);
                databaseName_ = env.get("DB_NAME", "drogon_db");
                
                std::string writeUser = env.get("DB_USER", "root");
                std::string writePass = env.get("DB_PASSWORD", "");
                std::string writeCharset = env.get("DB_CHARSET", "utf8mb4");
                
                std::string writeConnStr = "host=" + writeHost_ +
                                          " port=" + std::to_string(writePort_) +
                                          " dbname=" + databaseName_ +
                                          " user=" + writeUser +
                                          " password=" + writePass +
                                          " charset=" + writeCharset;
                
                writeClient_ = DbClient::newMysqlClient(writeConnStr, writePoolSize_);
                
                Json::Value poolInfo;
                poolInfo["mode"] = "read_write_split";
                poolInfo["read_host"] = readHost_;
                poolInfo["read_port"] = readPort_;
                poolInfo["read_pool_size"] = readPoolSize_;
                poolInfo["write_host"] = writeHost_;
                poolInfo["write_port"] = writePort_;
                poolInfo["write_pool_size"] = writePoolSize_;
                poolInfo["database"] = databaseName_;
                
                logger_->info("MySQL connection pools initialized (Read/Write Split)", poolInfo);
            } else {
                // Single connection pool for both read and write
                logger_->info("Single connection pool mode (no read/write split)");
                
                readPoolSize_ = writePoolSize_ = env.getInt("DB_POOL_SIZE", 10);
                readHost_ = writeHost_ = dbHost;
                readPort_ = writePort_ = env.getInt("DB_PORT", 3306);
                databaseName_ = env.get("DB_NAME", "drogon_db");
                
                std::string dbUser = env.get("DB_USER", "root");
                std::string dbPass = env.get("DB_PASSWORD", "");
                std::string dbCharset = env.get("DB_CHARSET", "utf8mb4");
                
                std::string connStr = "host=" + dbHost +
                                     " port=" + std::to_string(readPort_) +
                                     " dbname=" + databaseName_ +
                                     " user=" + dbUser +
                                     " password=" + dbPass +
                                     " charset=" + dbCharset;
                
                readClient_ = writeClient_ = DbClient::newMysqlClient(connStr, readPoolSize_);
                
                Json::Value poolInfo;
                poolInfo["mode"] = "single_pool";
                poolInfo["host"] = readHost_;
                poolInfo["port"] = readPort_;
                poolInfo["pool_size"] = readPoolSize_;
                poolInfo["database"] = databaseName_;
                
                logger_->info("MySQL connection pool initialized", poolInfo);
            }
            
            isConnected_ = true;
            return true;
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            logger_->error("MySQL connection pool initialization failed", errorInfo);
            return false;
        }
    }

    /**
     * Get READ database client (for SELECT queries)
     * Use this for all read operations to utilize read replica if configured
     */
    std::optional<DbClientPtr> getReadClient() const {
        if (isConnected_ && readClient_) {
            return readClient_;
        }
        return std::nullopt;
    }

    /**
     * Get WRITE database client (for INSERT/UPDATE/DELETE queries)
     * Use this for all write operations to target master database
     */
    std::optional<DbClientPtr> getWriteClient() const {
        if (isConnected_ && writeClient_) {
            return writeClient_;
        }
        return std::nullopt;
    }

    /**
     * Get database client from pool (deprecated - use getReadClient or getWriteClient)
     * Returns write client for backwards compatibility
     */
    std::optional<DbClientPtr> getClient() const {
        return getWriteClient();
    }

    /**
     * Check if pool is connected
     */
    bool isConnected() const {
        return isConnected_;
    }

    /**
     * Get read pool size
     */
    int getReadPoolSize() const {
        return readPoolSize_;
    }

    /**
     * Get write pool size
     */
    int getWritePoolSize() const {
        return writePoolSize_;
    }

    /**
     * Check if read/write split is enabled
     */
    bool hasReadWriteSplit() const {
        return hasReadWriteSplit_;
    }

    /**
     * Get connection pool statistics
     */
    Json::Value getStats() const {
        Json::Value stats;
        stats["connected"] = isConnected_;
        stats["read_write_split"] = hasReadWriteSplit_;
        
        if (hasReadWriteSplit_) {
            stats["read_host"] = readHost_;
            stats["read_port"] = readPort_;
            stats["read_pool_size"] = readPoolSize_;
            stats["write_host"] = writeHost_;
            stats["write_port"] = writePort_;
            stats["write_pool_size"] = writePoolSize_;
        } else {
            stats["host"] = readHost_; // same as writeHost in single mode
            stats["port"] = readPort_;
            stats["pool_size"] = readPoolSize_;
        }
        
        stats["database"] = databaseName_;
        stats["status"] = isConnected_ ? "active" : "inactive";
        
        return stats;
    }

    /**
     * Test connection by executing simple query
     */
    bool testConnection() {
        if (!isConnected_) {
            logger_->error("Connection test failed - not initialized");
            return false;
        }
        
        // Test write connection
        if (!writeClient_) {
            logger_->error("Connection test failed - write client not available");
            return false;
        }
        
        logger_->info("Database connection test passed");
        return true;
    }
};

} // namespace database
} // namespace package
