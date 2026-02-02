#include "cmd/CLI.h"
#include "cmd/http/Serve.h"
#include "cmd/database/Migrate.h"
#include "pkg/logger/Logger.h"
#include <iostream>
#include <string>

/**
 * Main entry point
 */
int main(int argc, char* argv[]) {
    // Create logger
    auto logger = std::make_shared<package::Logger>(package::Logger::INFO);
    
    // Parse command line arguments
    if (argc < 2) {
        cmd::CLI::showError("No command specified");
        cmd::CLI::showHelp();
        return 1;
    }

    std::string command = argv[1];

    // Handle help command
    if (command == "help" || command == "--help" || command == "-h") {
        cmd::CLI::showHelp();
        return 0;
    }

    // Handle http command
    if (command == "http") {
        if (argc < 3) {
            cmd::CLI::showError("No subcommand specified for 'http'");
            std::cerr << "Usage: ./drogon_boilerplate http serve\n";
            return 1;
        }

        std::string subcommand = argv[2];

        if (subcommand == "serve") {
            auto serveCmd = cmd::http::Serve(logger);
            return serveCmd.execute();
        } else {
            cmd::CLI::showError("Unknown subcommand '" + subcommand + "' for 'http'");
            std::cerr << "Available subcommands: serve\n";
            return 1;
        }
    }

    // Handle db:migrate command
    if (command == "db:migrate") {
        if (argc < 3) {
            cmd::CLI::showError("No action specified for 'db:migrate'");
            std::cerr << "Usage: ./drogon_boilerplate db:migrate [up|down|status|reset|create]\n";
            return 1;
        }

        std::string action = argv[2];

        if (action == "create") {
            if (argc < 4) {
                cmd::CLI::showError("No migration name specified");
                std::cerr << "Usage: ./drogon_boilerplate db:migrate create <migration_name>\n";
                std::cerr << "Example: ./drogon_boilerplate db:migrate create add_users_table\n";
                return 1;
            }
            std::string migrationName = argv[3];
            auto migrateCmd = cmd::database::Migrate(logger);
            return migrateCmd.createMigration(migrationName);
        }
        else if (action == "up" || action == "down" || action == "status" || action == "reset") {
            auto migrateCmd = cmd::database::Migrate(logger);
            return migrateCmd.execute(action);
        } else {
            cmd::CLI::showError("Unknown action '" + action + "' for 'db:migrate'");
            std::cerr << "Available actions: up, down, status, reset, create\n";
            return 1;
        }
    }

    // Unknown command
    cmd::CLI::showError("Unknown command '" + command + "'");
    cmd::CLI::showHelp();
    return 1;
}
