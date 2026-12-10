# Drogon Boilerplate

Boilerplate C++17 berbasis [Drogon Framework](https://github.com/drogonframework/drogon) dengan layered/clean architecture, CLI modular, database migration (format goose), dan response standar multi-bahasa.

## Daftar Isi

- [Fitur](#fitur)
- [Arsitektur](#arsitektur)
- [Struktur Direktori](#struktur-direktori)
- [Requirements](#requirements)
- [Quick Start](#quick-start)
- [Konfigurasi (.env)](#konfigurasi-env)
- [CLI Commands](#cli-commands)
- [Database Migrations](#database-migrations)
- [API Endpoints](#api-endpoints)
- [Response Format](#response-format)
- [Docker](#docker)
- [License](#license)

## Fitur

- Layered / Clean Architecture (router → usecase → factory → repository → entity)
- CLI modular (`http serve`, `db:migrate ...`)
- Migration SQL bergaya goose (`-- +goose Up/Down`)
- Koneksi database **terpisah** untuk migration dan HTTP service
- MySQL connection pool dengan dukungan **read/write split** (opsional)
- Response standar dengan pesan multi-bahasa (`config/msg.yaml`, `id`/`en`)
- Request logging JSON (pre-routing & post-handling advice)
- Konfigurasi via `.env`
- Dockerfile multi-stage (Alpine) dengan healthcheck

## Arsitektur

### Gambaran Umum

```mermaid
flowchart LR
    Client([Client])

    subgraph Binary["drogon_boilerplate (single binary)"]
        direction TB
        Main["main.cc<br/>CLI dispatcher"]
        Serve["cmd/http/Serve<br/>HTTP server"]
        Migrate["cmd/database/Migrate<br/>Migration CLI"]
    end

    DB[(MySQL)]
    Files[["migrations/*.sql"]]
    Env[[".env"]]
    Msg[["config/msg.yaml"]]

    Main -->|"http serve"| Serve
    Main -->|"db:migrate"| Migrate
    Client -->|HTTP| Serve
    Serve --> DB
    Migrate --> DB
    Migrate --> Files
    Serve -.reads.-> Env
    Serve -.reads.-> Msg
    Migrate -.reads.-> Env
```

### Layer Aplikasi

```mermaid
flowchart TB
    Client([HTTP Client])

    subgraph MW["Middleware (Drogon advice)"]
        Pre["PreRoutingAdvice<br/>catat start time"]
        Post["PostHandlingAdvice<br/>RequestLogger (JSON log)"]
    end

    subgraph Router["Router layer - app/router"]
        AppRouter["AppRouter<br/>wiring dependency"]
        Http["Http<br/>registerRoutes()"]
    end

    subgraph Usecase["Usecase layer - app/usecase"]
        HealthUC["HealthUsecase"]
        UserUC["UserUsecase<br/>validasi + business rules"]
    end

    subgraph Factory["Factory layer - app/factory"]
        UserFactory["UserFactory<br/>business logic user"]
    end

    subgraph Repo["Repository layer - app/repository"]
        IRepo["IRepository (interface)"]
        UserRepo["UserRepository<br/>MySQL / Drogon ORM"]
    end

    Entity["Entity - app/entity<br/>User"]
    Resp["appctx::Response<br/>name, message, data, meta"]
    Msg[["MessageLoader<br/>config/msg.yaml"]]

    subgraph Pkg["pkg / bootstrap"]
        Boot["bootstrap::Database"]
        Pool["MysqlPool<br/>read / write client"]
        Logger["Logger (JSON)"]
        EnvL["EnvLoader"]
    end

    DB[(MySQL)]

    Client --> Pre --> Http
    AppRouter --> Http
    Http --> HealthUC
    Http --> UserUC
    UserUC --> UserFactory
    UserFactory --> IRepo
    UserRepo -. implements .-> IRepo
    UserRepo --> Entity
    UserFactory --> Entity
    UserRepo --> Boot --> Pool --> DB
    HealthUC --> Resp
    UserUC --> Resp
    Resp --> Msg
    Resp --> Post --> Client
    Logger -.-> UserUC
    EnvL -.-> Boot
```

### Alur Startup (`http serve`)

```mermaid
sequenceDiagram
    autonumber
    participant M as main.cc
    participant S as cmd::http::Serve
    participant E as EnvLoader
    participant D as bootstrap::Database
    participant P as MysqlPool
    participant L as MessageLoader
    participant R as AppRouter
    participant H as router::Http
    participant App as drogon::app()

    M->>S: execute()
    S->>E: load(".env")
    S->>App: setThreadNum, addListener(host, port)
    S->>D: initialize(env)
    D->>P: initialize(env) + testConnection()
    P-->>D: OK
    S->>L: load("config/msg.yaml")
    S->>R: new AppRouter(logger, database, msgLoader)
    S->>R: initialize()
    R->>H: registerRoutes()
    H->>App: registerHandler(/in/health, /api/users ...)
    S->>App: run()
```

### Alur Request (contoh `GET /api/users/{id}`)

```mermaid
sequenceDiagram
    autonumber
    participant C as Client
    participant Pre as PreRoutingAdvice
    participant H as router::Http
    participant UC as UserUsecase
    participant F as UserFactory
    participant R as UserRepository
    participant DB as MySQL
    participant Post as PostHandlingAdvice

    C->>Pre: GET /api/users/1
    Pre->>H: simpan request_start_time
    H->>UC: getUser(1)
    UC->>UC: validasi id > 0
    UC->>F: findUserById(1)
    F->>R: findById(1)
    R->>DB: SELECT (read client)
    DB-->>R: row
    R-->>F: User entity
    F-->>UC: optional<User>
    UC-->>H: appctx::Response (autoLoad dari msg.yaml)
    H-->>C: JSON + HTTP status
    C-->>Post: (response selesai)
    Post->>Post: log request (latency, status, path, ...)
```

### Database Pool (Read/Write Split)

```mermaid
flowchart LR
    Repo["Repository"] -->|SELECT| RC["getReadClient()"]
    Repo -->|INSERT / UPDATE / DELETE| WC["getWriteClient()"]

    RC --> Check{"DB_READ_HOST<br/>diset?"}
    Check -- ya --> ReadPool[("Read Pool<br/>DB_READ_POOL_SIZE")]
    Check -- tidak --> SharedPool[("Shared Pool<br/>DB_POOL_SIZE")]
    WC --> WritePool[("Write Pool<br/>DB_POOL_SIZE")]
    WritePool -.sama jika tidak split.-> SharedPool
```

### Alur Migration

```mermaid
flowchart LR
    CLI["db:migrate &lt;action&gt;"] --> Env["EnvLoader<br/>DB_MIGRATION_* (fallback DB_*)"]
    Env --> MM["MigrationManager"]
    MM -->|baca| Files[["migrations/*.sql"]]
    MM -->|catat versi| Ver[("goose_db_version")]
    MM -->|eksekusi Up / Down| DB[(MySQL)]
```

## Struktur Direktori

```
.
├── CMakeLists.txt
├── Makefile
├── .env.example
├── config/
│   └── msg.yaml                 # Katalog pesan response (id/en)
├── migrations/                  # File migration SQL
├── deployment/
│   ├── dockerfiles/Dockerfile   # Multi-stage build (Alpine)
│   └── helm/
└── src/
    ├── main.cc                  # Entry point + CLI dispatcher
    ├── cmd/
    │   ├── CLI.h                # Help & error output
    │   ├── http/Serve.h         # Command: http serve
    │   └── database/Migrate.h   # Command: db:migrate
    ├── bootstrap/
    │   └── Database.h           # Inisialisasi database
    ├── config/
    │   └── MessageLoader.h      # Loader msg.yaml
    ├── app/
    │   ├── router/              # AppRouter (wiring), Http (routes)
    │   ├── middleware/          # RequestLogger
    │   ├── presentations/       # Request / Response DTO
    │   ├── appctx/Response.h    # Standard response
    │   ├── usecase/             # user/, health/
    │   ├── factory/UserFactory/ # Business logic + DI
    │   ├── repository/user/     # Data access (MySQL)
    │   └── entity/User.h        # Domain model
    └── pkg/
        ├── database/            # MysqlPool, MigrationManager, DatabaseHelper
        ├── logger/Logger.h      # JSON logger
        └── utils/EnvLoader.h    # Parser .env
```

## Requirements

- C++17 atau lebih baru
- CMake 3.5+
- Drogon Framework (dengan MySQL support)
- MySQL / MariaDB
- jsoncpp, yaml-cpp, OpenSSL, zlib, uuid

### Install Drogon (macOS)

```bash
brew install cmake jsoncpp yaml-cpp openssl mariadb-connector-c

git clone https://github.com/drogonframework/drogon
cd drogon
git submodule update --init
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_MYSQL=ON ..
make -j$(sysctl -n hw.ncpu)
sudo make install
```

> Drogon dari Homebrew belum tentu menyertakan MySQL, sebaiknya compile dari source.

### Install Drogon (Ubuntu/Debian)

```bash
sudo apt-get install git gcc g++ cmake libjsoncpp-dev libyaml-cpp-dev \
  uuid-dev openssl libssl-dev zlib1g-dev libmariadb-dev
git clone https://github.com/drogonframework/drogon
cd drogon
git submodule update --init
mkdir build && cd build
cmake -DBUILD_MYSQL=ON ..
make -j$(nproc) && sudo make install
```

## Quick Start

```bash
# 1. Siapkan konfigurasi
cp .env.example .env        # lalu sesuaikan DB_*

# 2. Build
make

# 3. Jalankan migration
./drogon_boilerplate db:migrate up

# 4. Jalankan server
./drogon_boilerplate http serve
```

Target Makefile:

| Perintah       | Fungsi                              |
|----------------|-------------------------------------|
| `make setup`   | Konfigurasi CMake di `build/`       |
| `make build`   | Build project (default)             |
| `make run`     | Build lalu jalankan `http serve`    |
| `make clean`   | Hapus `build/`                      |
| `make rebuild` | Clean + build                       |

## Konfigurasi (.env)

| Variabel | Default | Keterangan |
|---|---|---|
| `APP_NAME` | `Drogon Boilerplate` | Nama aplikasi |
| `APP_VERSION` | `1.0.0` | Versi aplikasi |
| `APP_HOST` | `0.0.0.0` | Alamat listen |
| `APP_PORT` | `8080` (contoh `.env`: `8081`) | Port HTTP |
| `APP_THREADS` | `16` | Jumlah thread Drogon |
| `APP_DEFAULT_LANG` | `en` | Bahasa default pesan (`id`/`en`) |
| `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER`, `DB_PASSWORD`, `DB_CHARSET` | `-`, `3306`, `drogon_db`, `root`, ``, `utf8mb4` | Koneksi database (write) |
| `DB_POOL_SIZE` | `10` | Ukuran pool write/shared |
| `DB_READ_HOST` | - | Jika diisi, mengaktifkan read/write split |
| `DB_READ_PORT`, `DB_READ_NAME`, `DB_READ_USER`, `DB_READ_PASSWORD`, `DB_READ_CHARSET` | fallback ke `DB_*` | Koneksi read replica |
| `DB_READ_POOL_SIZE` | `15` | Ukuran pool read |
| `DB_MIGRATION_HOST`, `_PORT`, `_NAME`, `_USER`, `_PASSWORD`, `_CHARSET` | fallback ke `DB_*` | Koneksi khusus migration |
| `MIGRATIONS_PATH` | `./migrations` | Direktori file migration |

## CLI Commands

```bash
./drogon_boilerplate http serve                 # Jalankan HTTP server
./drogon_boilerplate db:migrate create <name>   # Buat file migration baru
./drogon_boilerplate db:migrate up              # Apply semua migration pending
./drogon_boilerplate db:migrate down            # Rollback migration terakhir
./drogon_boilerplate db:migrate status          # Lihat status migration
./drogon_boilerplate db:migrate reset           # Rollback semua migration
./drogon_boilerplate help                       # Bantuan
```

## Database Migrations

### Format File

File berada di `migrations/` dengan nama `YYYYMMDDHHMMSS_description.sql`:

```sql
-- +goose Up
CREATE TABLE users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    email VARCHAR(255) NOT NULL UNIQUE
);

-- +goose Down
DROP TABLE users;
```

### Workflow

```bash
./drogon_boilerplate db:migrate create add_email_index   # generate file
# edit file migrations/<timestamp>_add_email_index.sql
./drogon_boilerplate db:migrate up
./drogon_boilerplate db:migrate status
```

Versi migration dicatat di tabel `goose_db_version` (`version_id`, `is_applied`, `tstamp`).

### Best Practices

1. Jangan ubah file migration yang sudah di-apply, buat migration baru.
2. Selalu uji `Down` migration.
3. Buat migration atomic (satu unit perubahan).
4. Commit file migration ke git.

### Troubleshooting

- **Migration gagal di tengah jalan**: cek `status`, perbaiki state database manual, sesuaikan `goose_db_version` bila perlu, lalu ulangi.
- **Tidak bisa rollback**: pastikan bagian `-- +goose Down` benar.
- **Konflik versi**: koordinasikan timestamp jika beberapa developer membuat migration bersamaan.

## API Endpoints

| Method | Path | Deskripsi |
|---|---|---|
| GET | `/in/health` | Health check |
| GET | `/api/users` | Daftar user |
| GET | `/api/users/{id}` | Detail user |
| POST | `/api/users` | Buat user |
| PUT | `/api/users/{id}` | Update user |
| DELETE | `/api/users/{id}` | Hapus user |

> Route `/api/users*` hanya terdaftar jika database tersedia (`hasDatabaseSupport()`).

### Contoh cURL

```bash
curl http://localhost:8081/in/health
curl http://localhost:8081/api/users
curl http://localhost:8081/api/users/1

curl -X POST http://localhost:8081/api/users \
  -H "Content-Type: application/json" \
  -d '{"name":"Test User","email":"test@example.com"}'

curl -X PUT http://localhost:8081/api/users/1 \
  -H "Content-Type: application/json" \
  -d '{"name":"Updated User","email":"updated@example.com"}'

curl -X DELETE http://localhost:8081/api/users/1
```

## Response Format

Semua response dibentuk oleh `appctx::Response`. Field `message` dan HTTP status diambil otomatis dari `config/msg.yaml` berdasarkan `name` (sesuai `APP_DEFAULT_LANG`). Field `data` dan `meta` hanya muncul jika terisi.

```json
{
  "name": "SUCCESS",
  "message": "Success",
  "data": {
    "id": 1,
    "name": "John Doe",
    "email": "john@example.com",
    "created_at": "2026-01-30 10:00:00",
    "updated_at": "2026-01-30 10:00:00"
  }
}
```

Contoh error:

```json
{
  "name": "DATA_NOT_FOUND",
  "message": "Data not found in our system."
}
```

Beberapa `name` yang tersedia: `SUCCESS` (200), `CREATED` (201), `VALIDATION_FAILURE` (400), `AUTHENTICATION_FAILURE` (401), `FORBIDDEN` (403), `ROUTE_FAILURE` (404), `DUPLICATE_ENTRY` (409), `DATA_NOT_FOUND` / `UNPROCESSABLE_ENTITY` (422), `INTERNAL_FAILURE` (500). Daftar lengkap ada di `config/msg.yaml`.

### Request Log

Setiap request dicatat dalam format JSON:

```json
{"agent":"curl/8.4.0","latency":0.0012,"level":"info","message":"request","method":"GET","path":"/in/health","remote_addr":"127.0.0.1","status":200,"tag":"http-request","time":"2026-01-30T12:00:00+0700"}
```

## Docker

```bash
docker build -f deployment/dockerfiles/Dockerfile -t drogon-boilerplate .
docker run -p 8081:8081 drogon-boilerplate
```

- Multi-stage build (builder + runtime Alpine), berjalan sebagai non-root user.
- Port `8081`, healthcheck ke `/in/health`.
- Perintah default: `./drogon_boilerplate http serve`.

## License

MIT License
