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

See [migrations/README.md](migrations/README.md) for more details.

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
