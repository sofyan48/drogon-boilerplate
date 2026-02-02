# Database Migrations

This project uses a migration system similar to [goose](https://github.com/pressly/goose) for managing database schema changes.

## Migration Files

Migration files are located in the `migrations/` directory and follow this naming convention:

```
YYYYMMDDHHMMSS_description.sql
```

Example: `20240101000001_create_users_table.sql`

## File Format

Each migration file contains two sections:

```sql
-- +goose Up
-- SQL statements for migration up (apply changes)
CREATE TABLE users (...);

-- +goose Down  
-- SQL statements for migration down (rollback changes)
DROP TABLE users;
```

## Commands

### Create New Migration
```bash
./drogon_boilerplate db:migrate create <migration_name>
```

Example:
```bash
./drogon_boilerplate db:migrate create add_posts_table
```

This will create a new file with format: `YYYYMMDDHHMMSS_migration_name.sql`

### Apply All Pending Migrations
```bash
./drogon_boilerplate db:migrate up
```

### Rollback Last Migration
```bash
./drogon_boilerplate db:migrate down
```

### Check Migration Status
```bash
./drogon_boilerplate db:migrate status
```

### Reset All Migrations (Rollback All)
```bash
./drogon_boilerplate db:migrate reset
```

## Creating New Migrations

### Using the create command (Recommended)

Use the built-in create command to automatically generate migration files:

```bash
./drogon_boilerplate db:migrate create add_users_table
```

This will create a timestamped file with the proper template structure.

### Manual creation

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

## Migration Tracking

Migrations are tracked in the `goose_db_version` table:

- `version_id`: The migration version (timestamp)
- `is_applied`: Boolean flag indicating if migration is applied
- `tstamp`: When the migration was applied

## Best Practices

1. **Never modify existing migration files** - Create new migrations to make changes
2. **Always test down migrations** - Ensure rollback works correctly
3. **Keep migrations atomic** - Each migration should be a complete unit of change
4. **Use transactions** - Wrap DDL statements in transactions when possible
5. **Version control** - Commit migration files to git

## Example Workflow

1. Create new migration file:
```bash
./drogon_boilerplate db:migrate create add_email_index
```

2. Edit the generated file (e.g., `migrations/20260130151107_addemailindex.sql`):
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

## Configuration

Set the migrations directory in `.env` (default: `./migrations`):

```bash
MIGRATIONS_PATH=./migrations
```

## Troubleshooting

### Migration failed halfway

If a migration fails, you may need to manually fix the database state before continuing:

1. Check what was applied using `status`
2. Manually fix the database if needed
3. Update the `goose_db_version` table manually if necessary
4. Retry the migration

### Cannot rollback

Ensure your down migrations are properly written and test them in development first.

### Version conflicts

If multiple developers create migrations at the same time, coordinate to ensure timestamps don't conflict.
