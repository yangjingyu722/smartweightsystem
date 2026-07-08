USE intelligent_weight_db;
SET NAMES utf8mb4;
SELECT COUNT(*) AS env_count FROM environment;
SELECT * FROM environment ORDER BY created_at DESC LIMIT 5;
SELECT COUNT(*) AS order_count FROM orders;
