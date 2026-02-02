#pragma once

#include "../factory/UserFactory/Factory.h"
#include "../../bootstrap/Database.h"
#include "../../config/MessageLoader.h"
#include "../../pkg/logger/Logger.h"
#include "../../pkg/database/DatabaseHelper.h"
#include <drogon/drogon.h>
#include <memory>

using namespace drogon;

namespace router {

class AppRouter : public std::enable_shared_from_this<AppRouter> {
private:
    std::shared_ptr<package::Logger> logger_;
    std::shared_ptr<bootstrap::Database> database_;
    std::shared_ptr<package::database::DatabaseHelper> dbHelper_;
    std::shared_ptr<factory::RepositoryFactory> repoFactory_;
    std::shared_ptr<config::MessageLoader> msgLoader_;

public:
    AppRouter(
        std::shared_ptr<package::Logger> logger,
        std::shared_ptr<bootstrap::Database> database,
        std::shared_ptr<config::MessageLoader> msgLoader
    ) : logger_(logger), database_(database), msgLoader_(msgLoader) {
        // Initialize request logger middleware
        this->initializeRequestLogger();
        
        // Initialize DatabaseHelper with read/write split support
        auto readClientOpt = database_->getReadClient();
        auto writeClientOpt = database_->getWriteClient();
        
        if (writeClientOpt.has_value()) {
            // Create DatabaseHelper with auto read/write detection
            DbClientPtr readPtr = readClientOpt.has_value() ? readClientOpt.value() : nullptr;
            
            dbHelper_ = std::make_shared<package::database::DatabaseHelper>(
                writeClientOpt.value(),  // Write client (master)
                readPtr,                 // Read client (slave/replica) or nullptr
                logger_
            );
            
            // Initialize repository factory with DatabaseHelper
            repoFactory_ = std::make_shared<factory::RepositoryFactory>(
                dbHelper_,
                logger_
            );
            
            Json::Value initInfo;
            initInfo["read_write_split"] = dbHelper_->hasReadWriteSplit();
            logger_->info("AppRouter initialized with DatabaseHelper", initInfo);
        }
    }

    void initializeRequestLogger();

    void initialize();

    std::shared_ptr<bootstrap::Database> getDatabase() const {
        return database_;
    }
    
    std::shared_ptr<package::database::DatabaseHelper> getDatabaseHelper() const {
        return dbHelper_;
    }

    std::shared_ptr<factory::RepositoryFactory> getRepositoryFactory() const {
        return repoFactory_;
    }

    std::shared_ptr<package::Logger> getLogger() const {
        return logger_;
    }

    std::shared_ptr<config::MessageLoader> getMessageLoader() const {
        return msgLoader_;
    }

    bool hasDatabaseSupport() const {
        return repoFactory_ != nullptr && dbHelper_ != nullptr;
    }
};

} // namespace router
