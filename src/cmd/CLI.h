#pragma once

#include <iostream>
#include <string>

namespace cmd {

/**
 * Command Line Interface Handler
 */
class CLI {
public:
    /**
     * Show help message
     */
    static void showHelp() {
        std::cout << "Drogon Boilerplate - Command Line Interface\n\n";
        std::cout << "Usage:\n";
        std::cout << "  ./drogon_boilerplate [command] [subcommand|action] [args...]\n\n";
        std::cout << "Available Commands:\n";
        std::cout << "  http serve                      Start HTTP server\n";
        std::cout << "  db:migrate create <name>        Create new migration file\n";
        std::cout << "  db:migrate up                   Apply all pending migrations\n";
        std::cout << "  db:migrate down                 Rollback last migration\n";
        std::cout << "  db:migrate status               Show migration status\n";
        std::cout << "  db:migrate reset                Rollback all migrations\n";
        std::cout << "  help                            Show this help message\n\n";
        std::cout << "Examples:\n";
        std::cout << "  ./drogon_boilerplate http serve\n";
        std::cout << "  ./drogon_boilerplate db:migrate create add_users_table\n";
        std::cout << "  ./drogon_boilerplate db:migrate up\n";
        std::cout << "  ./drogon_boilerplate db:migrate status\n";
    }

    /**
     * Show error message
     */
    static void showError(const std::string& message) {
        std::cerr << "Error: " << message << "\n\n";
    }
};

} // namespace cmd
