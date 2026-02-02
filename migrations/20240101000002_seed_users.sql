-- +goose Up
INSERT INTO users (name, email) VALUES 
    ('John Doe', 'john@example.com'),
    ('Jane Smith', 'jane@example.com'),
    ('Bob Wilson', 'bob@example.com')
ON DUPLICATE KEY UPDATE name=VALUES(name);

-- +goose Down
DELETE FROM users WHERE email IN ('john@example.com', 'jane@example.com', 'bob@example.com');
