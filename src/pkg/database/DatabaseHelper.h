#pragma once

#include "../logger/Logger.h"
#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
#include <memory>
#include <optional>
#include <vector>
#include <json/json.h>

using namespace drogon;
using namespace drogon::orm;

namespace package {
namespace database {

/**
 * Database Helper
 * Provides utility functions for database operations with automatic read/write splitting
 * Similar to Go's sql.DB interface with master-slave pattern from kaj-log-activities
 * 
 * Features:
 * - Auto-detect: QueryRow, QueryRows, Fetch, FetchRow use READ client (selector)
 * - Exec operations use WRITE client directly
 * - Falls back to write client if read client is not available
 */
class DatabaseHelper {
private:
    std::shared_ptr<Logger> logger_;
    DbClientPtr writeClient_;  // Master database for write operations
    DbClientPtr readClient_;   // Slave database for read operations (optional)
    bool hasReadWriteSplit_;

    /**
     * Selector function - automatically chooses the right client for read operations
     * If readClient is available, use it. Otherwise fall back to writeClient.
     * This mimics the selector() pattern from kaj-log-activities
     */
    DbClientPtr selector() const {
        if (readClient_) {
            return readClient_;
        }
        return writeClient_;
    }

public:
    /**
     * Constructor with separate read/write clients (master-slave mode)
     * @param writeClient Database client for write operations (master)
     * @param readClient Database client for read operations (slave/replica)
     * @param logger Logger instance for operation logging
     */
    DatabaseHelper(DbClientPtr writeClient, DbClientPtr readClient, std::shared_ptr<Logger> logger)
        : writeClient_(writeClient), readClient_(readClient), logger_(logger), 
          hasReadWriteSplit_(readClient != nullptr) {
        if (hasReadWriteSplit_) {
            logger_->info("DatabaseHelper initialized with read/write split mode");
        } else {
            logger_->info("DatabaseHelper initialized with single connection mode");
        }
    }

    /**
     * Constructor with single client (no read/write split)
     * @param client Database client for all operations
     * @param logger Logger instance for operation logging
     */
    DatabaseHelper(DbClientPtr client, std::shared_ptr<Logger> logger)
        : writeClient_(client), readClient_(nullptr), logger_(logger), 
          hasReadWriteSplit_(false) {
        logger_->info("DatabaseHelper initialized with single connection mode");
    }

    /**
     * Execute a query and return Result for DML operations (INSERT, UPDATE, DELETE)
     * Similar to sql.DB.Exec() in Go
     * USES WRITE CLIENT (Master) - Direct to writeClient_, not selector()
     * 
     * @param query SQL query string
     * @param args Query parameters (variadic)
     * @return Result containing affected rows and last insert ID
     * 
     * Example:
     *   auto result = helper->Exec("INSERT INTO users (name, email) VALUES (?, ?)", "John", "john@example.com");
     *   if (result) {
     *       LOG_INFO << "Inserted ID: " << result->insertId();
     *       LOG_INFO << "Affected rows: " << result->affectedRows();
     *   }
     */
    template<typename... Args>
    std::shared_future<Result> Exec(const std::string& query, Args&&... args) {
        if (!writeClient_) {
            logger_->error("Database write client not initialized");
            throw std::runtime_error("Database write client not initialized");
        }

        try {
            Json::Value queryLog = createQueryLog(query, "WRITE");
            logger_->debug("Executing query on WRITE client", queryLog);
            return writeClient_->execSqlAsyncFuture(query, std::forward<Args>(args)...);
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            errorInfo["query"] = query;
            errorInfo["mode"] = "WRITE";
            logger_->error("Query execution failed", errorInfo);
            throw;
        }
    }

    /**
     * Execute a query using callback pattern for DML operations
     * USES WRITE CLIENT (Master) - Direct to writeClient_, not selector()
     * 
     * @param query SQL query string
     * @param callback Callback function(Result)
     * @param exceptionCallback Exception callback function
     * @param args Query parameters (variadic)
     * 
     * Example:
     *   helper->ExecWithCallback(
     *       "UPDATE users SET name = ? WHERE id = ?",
     *       [](const Result& result) {
     *           LOG_INFO << "Updated rows: " << result.affectedRows();
     *       },
     *       [](const DrogonDbException& e) {
     *           LOG_ERROR << "Error: " << e.base().what();
     *       },
     *       "Jane", 1
     *   );
     */
    template<typename... Args>
    void ExecWithCallback(
        const std::string& query,
        const std::function<void(const Result&)>& callback,
        const std::function<void(const DrogonDbException&)>& exceptionCallback,
        Args&&... args
    ) {
        if (!writeClient_) {
            logger_->error("Database write client not initialized");
            return;
        }

        try {
            Json::Value queryLog = createQueryLog(query, "WRITE");
            logger_->debug("Executing query with callback on WRITE client", queryLog);
            writeClient_->execSqlAsync(
                query,
                callback,
                exceptionCallback,
                std::forward<Args>(args)...
            );
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            errorInfo["query"] = query;
            errorInfo["mode"] = "WRITE";
            logger_->error("Query execution failed", errorInfo);
        }
    }

    /**
     * Execute a query and return multiple rows
     * Similar to sql.DB.Query() in Go
     * USES READ CLIENT (Slave) - Via selector() for read operations
     * 
     * @param query SQL query string
     * @param args Query parameters (variadic)
     * @return Future containing Result with multiple rows
     * 
     * Example:
     *   auto resultFuture = helper->QueryRows("SELECT * FROM users WHERE age > ?", 18);
     *   auto result = resultFuture.get();
     *   for (size_t i = 0; i < result.size(); ++i) {
     *       auto row = result[i];
     *       LOG_INFO << "User: " << row["name"].as<std::string>();
     *   }
     */
    template<typename... Args>
    std::shared_future<Result> QueryRows(const std::string& query, Args&&... args) {
        DbClientPtr client = selector();
        if (!client) {
            logger_->error("Database client not initialized");
            throw std::runtime_error("Database client not initialized");
        }

        try {
            Json::Value queryLog = createQueryLog(query, hasReadWriteSplit_ ? "READ" : "SINGLE");
            logger_->debug("Querying rows", queryLog);
            return client->execSqlAsyncFuture(query, std::forward<Args>(args)...);
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            errorInfo["query"] = query;
            errorInfo["mode"] = hasReadWriteSplit_ ? "READ" : "SINGLE";
            logger_->error("Query rows failed", errorInfo);
            throw;
        }
    }

    /**
     * Execute a query using callback pattern for SELECT operations
     * USES READ CLIENT (Slave) - Via selector() for read operations
     * 
     * @param query SQL query string
     * @param callback Callback function(Result)
     * @param exceptionCallback Exception callback function
     * @param args Query parameters (variadic)
     * 
     * Example:
     *   helper->QueryRowsWithCallback(
     *       "SELECT * FROM users WHERE status = ?",
     *       [](const Result& result) {
     *           for (size_t i = 0; i < result.size(); ++i) {
     *               LOG_INFO << "User: " << result[i]["name"].as<std::string>();
     *           }
     *       },
     *       [](const DrogonDbException& e) {
     *           LOG_ERROR << "Error: " << e.base().what();
     *       },
     *       "active"
     *   );
     */
    template<typename... Args>
    void QueryRowsWithCallback(
        const std::string& query,
        const std::function<void(const Result&)>& callback,
        const std::function<void(const DrogonDbException&)>& exceptionCallback,
        Args&&... args
    ) {
        DbClientPtr client = selector();
        if (!client) {
            logger_->error("Database client not initialized");
            return;
        }

        try {
            Json::Value queryLog = createQueryLog(query, hasReadWriteSplit_ ? "READ" : "SINGLE");
            logger_->debug("Querying rows with callback", queryLog);
            client->execSqlAsync(
                query,
                callback,
                exceptionCallback,
                std::forward<Args>(args)...
            );
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            errorInfo["query"] = query;
            errorInfo["mode"] = hasReadWriteSplit_ ? "READ" : "SINGLE";
            logger_->error("Query rows with callback failed", errorInfo);
        }
    }

    /**
     * Execute a query and return single row
     * Similar to sql.DB.QueryRow() in Go
     * USES READ CLIENT (Slave) - Via selector() for read operations
     * 
     * @param query SQL query string
     * @param args Query parameters (variadic)
     * @return Future containing Result with single row (or empty if not found)
     * 
     * Example:
     *   auto resultFuture = helper->QueryRow("SELECT * FROM users WHERE id = ?", 1);
     *   auto result = resultFuture.get();
     *   if (result.size() > 0) {
     *       auto row = result[0];
     *       LOG_INFO << "User found: " << row["name"].as<std::string>();
     *   }
     */
    template<typename... Args>
    std::shared_future<Result> QueryRow(const std::string& query, Args&&... args) {
        DbClientPtr client = selector();
        if (!client) {
            logger_->error("Database client not initialized");
            throw std::runtime_error("Database client not initialized");
        }

        try {
            Json::Value queryLog = createQueryLog(query, hasReadWriteSplit_ ? "READ" : "SINGLE");
            logger_->debug("Querying single row", queryLog);
            // Add LIMIT 1 to optimize query if not already present
            std::string optimizedQuery = query;
            if (query.find("LIMIT") == std::string::npos && 
                query.find("limit") == std::string::npos) {
                optimizedQuery += " LIMIT 1";
            }
            return client->execSqlAsyncFuture(optimizedQuery, std::forward<Args>(args)...);
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            errorInfo["query"] = query;
            errorInfo["mode"] = hasReadWriteSplit_ ? "READ" : "SINGLE";
            logger_->error("Query row failed", errorInfo);
            throw;
        }
    }

    /**
     * Fetch multiple records into a vector of models
     * Similar to scanning multiple rows into a struct slice in Go
     * USES READ CLIENT (Slave) - Via selector() for read operations
     * 
     * @param query SQL query string
     * @param args Query parameters (variadic)
     * @return Future containing vector of model instances
     * 
     * Example:
     *   auto usersFuture = helper->Fetch<model::User>("SELECT * FROM users WHERE age > ?", 18);
     *   auto users = usersFuture.get();
     *   for (const auto& user : users) {
     *       LOG_INFO << "User: " << user.getValueOfName();
     *   }
     */
    template<typename T, typename... Args>
    std::shared_future<std::vector<T>> Fetch(const std::string& query, Args&&... args) {
        DbClientPtr client = selector();
        if (!client) {
            logger_->error("Database client not initialized");
            throw std::runtime_error("Database client not initialized");
        }

        try {
            Json::Value queryLog = createQueryLog(query, hasReadWriteSplit_ ? "READ" : "SINGLE");
            logger_->debug("Fetching records", queryLog);
            
            // For custom queries, we execute and map manually
            auto promise = std::make_shared<std::promise<std::vector<T>>>();
            auto future = promise->get_future().share();
            
            client->execSqlAsync(
                query,
                [promise, this](const Result& result) {
                    try {
                        std::vector<T> records;
                        for (size_t i = 0; i < result.size(); ++i) {
                            T record(result[i]);
                            records.push_back(record);
                        }
                        promise->set_value(records);
                    } catch (const std::exception& e) {
                        promise->set_exception(std::current_exception());
                    }
                },
                [promise, this](const DrogonDbException& e) {
                    Json::Value errorInfo;
                    errorInfo["error"] = e.base().what();
                    logger_->error("Fetch records failed", errorInfo);
                    promise->set_exception(std::make_exception_ptr(e));
                },
                std::forward<Args>(args)...
            );
            
            return future;
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            errorInfo["query"] = query;
            errorInfo["mode"] = hasReadWriteSplit_ ? "READ" : "SINGLE";
            logger_->error("Fetch operation failed", errorInfo);
            throw;
        }
    }

    /**
     * Fetch single record into a model
     * Similar to scanning a single row into a struct in Go
     * USES READ CLIENT (Slave) - Via selector() for read operations
     * 
     * @param query SQL query string
     * @param args Query parameters (variadic)
     * @return Future containing optional model instance (nullopt if not found)
     * 
     * Example:
     *   auto userFuture = helper->FetchRow<model::User>("SELECT * FROM users WHERE id = ?", 1);
     *   auto userOpt = userFuture.get();
     *   if (userOpt.has_value()) {
     *       LOG_INFO << "User found: " << userOpt->getValueOfName();
     *   }
     */
    template<typename T, typename... Args>
    std::shared_future<std::optional<T>> FetchRow(const std::string& query, Args&&... args) {
        DbClientPtr client = selector();
        if (!client) {
            logger_->error("Database client not initialized");
            throw std::runtime_error("Database client not initialized");
        }

        try {
            Json::Value queryLog = createQueryLog(query, hasReadWriteSplit_ ? "READ" : "SINGLE");
            logger_->debug("Fetching single record", queryLog);
            
            // Add LIMIT 1 to optimize query
            std::string optimizedQuery = query;
            if (query.find("LIMIT") == std::string::npos && 
                query.find("limit") == std::string::npos) {
                optimizedQuery += " LIMIT 1";
            }
            
            auto promise = std::make_shared<std::promise<std::optional<T>>>();
            auto future = promise->get_future().share();
            
            client->execSqlAsync(
                optimizedQuery,
                [promise, this](const Result& result) {
                    try {
                        if (result.size() > 0) {
                            T record(result[0]);
                            promise->set_value(record);
                        } else {
                            promise->set_value(std::nullopt);
                        }
                    } catch (const std::exception& e) {
                        promise->set_exception(std::current_exception());
                    }
                },
                [promise, this](const DrogonDbException& e) {
                    Json::Value errorInfo;
                    errorInfo["error"] = e.base().what();
                    logger_->error("Fetch row failed", errorInfo);
                    promise->set_exception(std::make_exception_ptr(e));
                },
                std::forward<Args>(args)...
            );
            
            return future;
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            errorInfo["query"] = query;
            errorInfo["mode"] = hasReadWriteSplit_ ? "READ" : "SINGLE";
            logger_->error("Fetch row operation failed", errorInfo);
            throw;
        }
    }

    /**
     * Begin a new transaction
     * Similar to sql.DB.BeginTx() in Go
     * USES WRITE CLIENT (Master) - Transactions always on master
     * 
     * @param callback Success callback with transaction object
     * @param exceptionCallback Error callback
     * 
     * Example:
     *   helper->BeginTx(
     *       [](const std::shared_ptr<Transaction>& trans) {
     *           trans->execSqlAsync(
     *               "INSERT INTO users (name) VALUES (?)",
     *               [trans](const Result& result) {
     *                   LOG_INFO << "Inserted, committing...";
     *                   // Transaction auto-commits when shared_ptr goes out of scope
     *                   // or you can manually commit/rollback
     *               },
     *               [trans](const DrogonDbException& e) {
     *                   LOG_ERROR << "Error, rolling back...";
     *               },
     *               "John"
     *           );
     *       },
     *       [](const DrogonDbException& e) {
     *           LOG_ERROR << "Transaction start failed: " << e.base().what();
     *       }
     *   );
     */
    void BeginTx(
        const std::function<void(const std::shared_ptr<Transaction>&)>& callback
    ) {
        if (!writeClient_) {
            logger_->error("Database write client not initialized");
            return;
        }

        try {
            logger_->debug("Beginning transaction on WRITE client");
            writeClient_->newTransactionAsync(
                [callback, this](const std::shared_ptr<Transaction>& trans) {
                    logger_->debug("Transaction started");
                    callback(trans);
                }
            );
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            logger_->error("Begin transaction failed", errorInfo);
        }
    }

    /**
     * Test database connection (ping)
     * Similar to sql.DB.Ping() in Go
     * Tests both write and read connections if read/write split is enabled
     * 
     * @return Future containing bool (true if connected, false otherwise)
     * 
     * Example:
     *   auto pingFuture = helper->Ping();
     *   bool isConnected = pingFuture.get();
     *   if (isConnected) {
     *       LOG_INFO << "Database is connected";
     *   }
     */
    std::shared_future<bool> Ping() {
        auto promise = std::make_shared<std::promise<bool>>();
        auto future = promise->get_future().share();

        if (!writeClient_) {
            logger_->error("Database write client not initialized");
            promise->set_value(false);
            return future;
        }

        try {
            logger_->debug("Pinging database");
            
            // Test write connection
            writeClient_->execSqlAsync(
                "SELECT 1",
                [promise, this](const Result& result) {
                    // If read client exists, test it too
                    if (hasReadWriteSplit_ && readClient_) {
                        readClient_->execSqlAsync(
                            "SELECT 1",
                            [promise, this](const Result& result) {
                                logger_->debug("Database ping successful (write + read)");
                                promise->set_value(true);
                            },
                            [promise, this](const DrogonDbException& e) {
                                Json::Value errorInfo;
                                errorInfo["error"] = e.base().what();
                                errorInfo["connection"] = "read";
                                logger_->error("Database read ping failed", errorInfo);
                                promise->set_value(false);
                            }
                        );
                    } else {
                        logger_->debug("Database ping successful (write only)");
                        promise->set_value(true);
                    }
                },
                [promise, this](const DrogonDbException& e) {
                    Json::Value errorInfo;
                    errorInfo["error"] = e.base().what();
                    errorInfo["connection"] = "write";
                    logger_->error("Database write ping failed", errorInfo);
                    promise->set_value(false);
                }
            );
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            logger_->error("Ping operation failed", errorInfo);
            promise->set_value(false);
        }

        return future;
    }

    /**
     * Ping database with callback pattern
     * Tests both write and read connections if read/write split is enabled
     * 
     * @param callback Success callback
     * @param exceptionCallback Error callback
     */
    void PingWithCallback(
        const std::function<void(bool)>& callback,
        const std::function<void(const DrogonDbException&)>& exceptionCallback = nullptr
    ) {
        if (!writeClient_) {
            logger_->error("Database write client not initialized");
            if (callback) {
                callback(false);
            }
            return;
        }

        try {
            logger_->debug("Pinging database");
            
            writeClient_->execSqlAsync(
                "SELECT 1",
                [callback, exceptionCallback, this](const Result& result) {
                    // If read client exists, test it too
                    if (hasReadWriteSplit_ && readClient_) {
                        readClient_->execSqlAsync(
                            "SELECT 1",
                            [callback, this](const Result& result) {
                                logger_->debug("Database ping successful (write + read)");
                                if (callback) {
                                    callback(true);
                                }
                            },
                            [callback, exceptionCallback, this](const DrogonDbException& e) {
                                Json::Value errorInfo;
                                errorInfo["error"] = e.base().what();
                                errorInfo["connection"] = "read";
                                logger_->error("Database read ping failed", errorInfo);
                                
                                if (callback) {
                                    callback(false);
                                }
                                if (exceptionCallback) {
                                    exceptionCallback(e);
                                }
                            }
                        );
                    } else {
                        logger_->debug("Database ping successful (write only)");
                        if (callback) {
                            callback(true);
                        }
                    }
                },
                [callback, exceptionCallback, this](const DrogonDbException& e) {
                    Json::Value errorInfo;
                    errorInfo["error"] = e.base().what();
                    errorInfo["connection"] = "write";
                    logger_->error("Database write ping failed", errorInfo);
                    
                    if (callback) {
                        callback(false);
                    }
                    if (exceptionCallback) {
                        exceptionCallback(e);
                    }
                }
            );
        } catch (const std::exception& e) {
            Json::Value errorInfo;
            errorInfo["error"] = e.what();
            logger_->error("Ping operation failed", errorInfo);
            
            if (callback) {
                callback(false);
            }
        }
    }

    /**
     * Get the underlying write database client
     */
    DbClientPtr getWriteClient() const {
        return writeClient_;
    }

    /**
     * Get the underlying read database client
     */
    DbClientPtr getReadClient() const {
        return readClient_;
    }

    /**
     * Check if read/write split is enabled
     */
    bool hasReadWriteSplit() const {
        return hasReadWriteSplit_;
    }

private:
    /**
     * Create query log for debugging
     */
    Json::Value createQueryLog(const std::string& query, const std::string& mode = "SINGLE") const {
        Json::Value log;
        log["query"] = query;
        log["mode"] = mode;
        return log;
    }
};

} // namespace database
} // namespace package
