# Drogon Boilerplate

Boilerplate project untuk Drogon Framework dengan clean architecture dan database migrations.

## Features

- ✅ Clean Architecture pattern
- ✅ Modular command-line interface
- ✅ Database migrations (goose-like)
- ✅ **Separate database connections** for migrations and HTTP service
- ✅ MySQL connection pooling
- ✅ Structured logging
- ✅ Environment configuration
- ✅ Response standardization

## Quick Start

### Build Project
```bash
make
```

### Run Server
```bash
./drogon_boilerplate http serve
```

### Database Migrations

Create new migration:
```bash
./drogon_boilerplate db:migrate create <migration_name>
```

Apply migrations:
```bash
./drogon_boilerplate db:migrate up
```

Check migration status:
```bash
./drogon_boilerplate db:migrate status
```

Rollback last migration:
```bash
./drogon_boilerplate db:migrate down
```

Reset all migrations:
```bash
./drogon_boilerplate db:migrate reset
```

## Database Migrations Detail

### Migration Files

Migration files are located in the `migrations/` directory and follow this naming convention:

```
YYYYMMDDHHMMSS_description.sql
```

Example: `20240101000001_create_users_table.sql`

### File Format

Each migration file contains two sections:

```sql
-- +goose Up
-- SQL statements for migration up (apply changes)
CREATE TABLE users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    email VARCHAR(255) NOT NULL UNIQUE
);

-- +goose Down  
-- SQL statements for migration down (rollback changes)
DROP TABLE users;
```

### Creating New Migrations

#### Using the create command (Recommended)

Use the built-in create command to automatically generate migration files:

```bash
./drogon_boilerplate db:migrate create add_users_table
```

This will create a timestamped file with the proper template structure.

#### Manual creation

Alternatively, create a new file in `migrations/` directory with the timestamp and description:

```bash
touch migrations/$(date +%Y%m%d%H%M%S)_add_users_table.sql
```

Then edit the file and add your up/down SQL:

```sql
-- +goose Up
CREATE TABLE new_table (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(255) NOT NULL
);

-- +goose Down
DROP TABLE new_table;
```

### Migration Tracking

Migrations are tracked in the `goose_db_version` table:

- `version_id`: The migration version (timestamp)
- `is_applied`: Boolean flag indicating if migration is applied
- `tstamp`: When the migration was applied

### Best Practices

1. **Never modify existing migration files** - Create new migrations to make changes
2. **Always test down migrations** - Ensure rollback works correctly
3. **Keep migrations atomic** - Each migration should be a complete unit of change
4. **Use transactions** - Wrap DDL statements in transactions when possible
5. **Version control** - Commit migration files to git

### Example Workflow

1. Create new migration file:
```bash
./drogon_boilerplate db:migrate create add_email_index
```

2. Edit the generated file (e.g., `migrations/20260130151107_add_email_index.sql`):
```sql
-- +goose Up
ALTER TABLE users ADD INDEX idx_email (email);

-- +goose Down
ALTER TABLE users DROP INDEX idx_email;
```

3. Apply migration:
```bash
./drogon_boilerplate db:migrate up
```

4. Check status:
```bash
./drogon_boilerplate db:migrate status
```

### Configuration

Set the migrations directory in `.env` (default: `./migrations`):

```bash
MIGRATIONS_PATH=./migrations
```

### Troubleshooting

**Migration failed halfway**

If a migration fails, you may need to manually fix the database state before continuing:

1. Check what was applied using `status`
2. Manually fix the database if needed
3. Update the `goose_db_version` table manually if necessary
4. Retry the migration

**Cannot rollback**

Ensure your down migrations are properly written and test them in development first.

**Version conflicts**

If multiple developers create migrations at the same time, coordinate to ensure timestamps don't conflict.

## CLI Commands

```bash
# Server
./drogon_boilerplate http serve

# Migrations
./drogon_boilerplate db:migrate create <name>
./drogon_boilerplate db:migrate up
./drogon_boilerplate db:migrate down
./drogon_boilerplate db:migrate status
./drogon_boilerplate db:migrate reset

# Help
./drogon_boilerplate help
```

## Arsitektur

Project ini mengimplementasikan arsitektur berlapis dengan prinsip Clean Architecture:

```
┌─────────────────────────────────────────┐
│          Presentation Layer             │
│         (HTTP Controllers)              │
└──────────────┬──────────────────────────┘
               │
┌──────────────▼──────────────────────────┐
│           Usecase Layer                 │
│        (Business Logic)                 │
└──────────────┬──────────────────────────┘
               │
┌──────────────▼──────────────────────────┐
│         Repository Layer                │
│      (Data Access - MySQL)              │
└──────────────┬──────────────────────────┘
               │
┌──────────────▼──────────────────────────┐
│           Entity Layer                  │
│        (Domain Models)                  │
└─────────────────────────────────────────┘
```

### Struktur Direktori

```
src/
├── entity/              # Domain models/entities
│   └── User.h
├── repository/          # Data access layer
│   ├── IRepository.h
│   └── UserRepository.h
├── factory/             # Factory pattern untuk DI
│   ├── Factory.h
│   └── Factory.cc
├── usecase/             # Business logic layer
│   └── UserUsecase.h
├── presentation/        # HTTP controllers
│   └── UserController.h
├── router/              # Routing dan wiring
│   └── AppRouter.h
├── package/             # Utility packages
│   └── Logger.h
└── main.cc              # Bootstrap dan transport layer
```

## Fitur

### 1. Entity Layer
- Base entity class dengan JSON serialization
- Contoh: User entity dengan getters/setters

### 2. Repository Layer
- Interface pattern untuk abstraksi data access
- MySQL implementation dengan Drogon ORM
- Support CRUD operations

### 3. Factory Pattern
- Dependency injection menggunakan factory
- Repository factory
- Usecase factory

### 4. Usecase Layer
- Business logic layer
- Validasi dan business rules
- Isolated dari framework

### 5. Presentation Layer
- HTTP controllers/handlers
- RESTful API endpoints
- JSON request/response

### 6. Router
- Centralized routing configuration
- Dependency wiring
- Auto-registration

### 7. Package
- **JSON Logger**: Logging dalam format JSON dengan level (DEBUG, INFO, WARNING, ERROR)

### 8. Bootstrap & Transport
- HTTP server configuration
- Database connection setup
- Application lifecycle management

## Requirements

- C++17 or higher
- CMake 3.5+
- Drogon Framework
- MySQL
- jsoncpp

### Install Drogon (macOS)

**Option 1: Quick Install (Recommended)**
```bash
# Run automated install script with MySQL support
chmod +x install_drogon_mysql.sh
./install_drogon_mysql.sh
```

Script ini akan:
- Install semua dependencies yang diperlukan (cmake, jsoncpp, openssl, mysql-client, mariadb-connector-c)
- Clone Drogon framework dari GitHub
- Build Drogon dengan MySQL support
- Install ke sistem

**Option 2: Manual Homebrew Install**
```bash
# Install dependencies
brew install cmake jsoncpp openssl

# Install Drogon (basic, without MySQL by default)
brew tap drogonframework/drogon
brew install drogon
```

> ⚠️ **Note**: Homebrew Drogon might not include MySQL support by default. Use Option 1 for guaranteed MySQL support.

**Option 3: Manual Compile from Source**
```bash
# Install dependencies
brew install cmake jsoncpp openssl mariadb-connector-c

# Clone dan build Drogon
git clone https://github.com/drogonframework/drogon
cd drogon
git submodule update --init
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(sysctl -n hw.ncpu)
sudo make install
```

### Install Drogon (Ubuntu/Debian)

```bash
sudo apt-get install git gcc g++ cmake libjsoncpp-dev uuid-dev openssl libssl-dev zlib1g-dev
git clone https://github.com/drogonframework/drogon
cd drogon
git submodule update --init
mkdir build
cd build
cmake ..
make && sudo make install
```
## Build & Run

### Build

```bash
mkdir build
cd build
cmake ..
make
```

### Run

```bash
./bin/drogon_boilerplate
```

Atau dengan custom config:

```bash
./bin/drogon_boilerplate /path/to/config.json
```

## API Endpoints

### Health Check

```bash
GET /health
```

Response:
```json
{
  "status": "healthy",
  "timestamp": "2026-01-30 12:00:00"
}
```

### User Endpoints

#### Get All Users

```bash
GET /api/users
```

Response:
```json
{
  "success": true,
  "data": [
    {
      "id": 1,
      "name": "John Doe",
      "email": "john@example.com",
      "created_at": "2026-01-30 10:00:00",
      "updated_at": "2026-01-30 10:00:00"
    }
  ],
  "count": 1
}
```

#### Get User by ID

```bash
GET /api/users/1
```

Response:
```json
{
  "success": true,
  "data": {
    "id": 1,
    "name": "John Doe",
    "email": "john@example.com",
    "created_at": "2026-01-30 10:00:00",
    "updated_at": "2026-01-30 10:00:00"
  }
}
```

#### Create User

```bash
POST /api/users
Content-Type: application/json

{
  "name": "New User",
  "email": "newuser@example.com"
}
```

Response:
```json
{
  "success": true,
  "message": "User created successfully"
}
```

#### Update User

```bash
PUT /api/users/1
Content-Type: application/json

{
  "name": "Updated Name",
  "email": "updated@example.com"
}
```

Response:
```json
{
  "success": true,
  "message": "User updated successfully"
}
```

#### Delete User

```bash
DELETE /api/users/1
```

Response:
```json
{
  "success": true,
  "message": "User deleted successfully"
}
```

## Testing dengan cURL

```bash
# Health check
curl http://localhost:8080/health

# Get all users
curl http://localhost:8080/api/users

# Get user by ID
curl http://localhost:8080/api/users/1

# Create user
curl -X POST http://localhost:8080/api/users \
  -H "Content-Type: application/json" \
  -d '{"name":"Test User","email":"test@example.com"}'

# Update user
curl -X PUT http://localhost:8080/api/users/1 \
  -H "Content-Type: application/json" \
  -d '{"name":"Updated User","email":"updated@example.com"}'

# Delete user
curl -X DELETE http://localhost:8080/api/users/1
```

## JSON Logging

Semua log di-output dalam format JSON:

```json
{"timestamp":"2026-01-30 12:00:00","level":"INFO","message":"Starting server","extra":{"app_name":"Drogon Boilerplate","version":"1.0.0"}}
{"timestamp":"2026-01-30 12:00:01","level":"INFO","message":"Server will listen on 0.0.0.0:8080"}
{"timestamp":"2026-01-30 12:00:02","level":"INFO","message":"Database configured: drogon_db"}
```

## License

MIT License
