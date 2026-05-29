CREATE DATABASE IF NOT EXISTS `keyi_kami` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_bin;
SET GLOBAL event_scheduler = ON;
USE keyi_kami;

CREATE TABLE IF NOT EXISTS users (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  role TINYINT UNSIGNED NOT NULL DEFAULT 1,
  secret_id CHAR(16) NOT NULL UNIQUE,
  secret_key CHAR(24) NOT NULL,
  coin INT UNSIGNED NOT NULL DEFAULT 0,
  session_limit SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  nickname VARCHAR(255) NOT NULL,
  email VARCHAR(255) NOT NULL UNIQUE,
  phone VARCHAR(20) DEFAULT NULL UNIQUE,
  password VARCHAR(255) NOT NULL,
  vip_expired_at DATETIME DEFAULT NULL,
  created_at DATETIME DEFAULT CURRENT_TIMESTAMP
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;


CREATE TABLE IF NOT EXISTS cloud_computing (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  owner INT UNSIGNED NOT NULL,
  name VARCHAR(16) NOT NULL,
  remark VARCHAR(100) DEFAULT NULL,
  env BLOB DEFAULT NULL,
  code BLOB DEFAULT NULL,
  FOREIGN KEY (owner) REFERENCES users(id) ON DELETE CASCADE
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;

CREATE TABLE IF NOT EXISTS mould (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  owner INT UNSIGNED NOT NULL,
  project INT UNSIGNED DEFAULT NULL,
  name VARCHAR(255) NOT NULL,
  prefix VARCHAR(5) DEFAULT NULL,
  type TINYINT NOT NULL,
  amount INT UNSIGNED NOT NULL,
  session_limit SMALLINT UNSIGNED DEFAULT 1,
  remark VARCHAR(255) NOT NULL,
  FOREIGN KEY (owner) REFERENCES users(id) ON DELETE CASCADE
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;

CREATE TABLE IF NOT EXISTS project (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  owner INT UNSIGNED NOT NULL,
  cloud_computing_id INT UNSIGNED DEFAULT NULL,
  account_init_mould_id INT UNSIGNED DEFAULT NULL,
  name VARCHAR(16) NOT NULL,
  notice VARCHAR(500) NOT NULL,
  data TINYBLOB NOT NULL,
  FOREIGN KEY (owner) REFERENCES users(id) ON DELETE CASCADE,
  FOREIGN KEY (cloud_computing_id) REFERENCES cloud_computing(id) ON DELETE SET NULL,
  FOREIGN KEY (account_init_mould_id) REFERENCES mould(id) ON DELETE SET NULL
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;

CREATE TABLE IF NOT EXISTS account (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  owner INT UNSIGNED NOT NULL,
  project_id INT UNSIGNED NOT NULL,
  username VARCHAR(255) NOT NULL,
  password VARCHAR(255) DEFAULT NULL,
  nickname VARCHAR(32) DEFAULT NULL,
  extra_data VARCHAR(4096) DEFAULT NULL,
  charge_type TINYINT UNSIGNED NOT NULL,
  amount_or_expired_time INT UNSIGNED NOT NULL,
  session_limit SMALLINT UNSIGNED DEFAULT 1,
  active BOOL DEFAULT TRUE,
  last_login_at DATETIME DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY (owner) REFERENCES users(id) ON DELETE CASCADE,
  FOREIGN KEY (project_id) REFERENCES project(id) ON DELETE CASCADE,
  UNIQUE KEY (project_id, username)
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;

CREATE TABLE IF NOT EXISTS key_card (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  code CHAR(24) NOT NULL UNIQUE,
  account_id INT UNSIGNED DEFAULT NULL,
  name VARCHAR(255) NOT NULL,
  charge_type TINYINT UNSIGNED NOT NULL,
  amount INT UNSIGNED NOT NULL,
  session_limit SMALLINT UNSIGNED DEFAULT 1,
  owner INT UNSIGNED NOT NULL,
  project_id INT UNSIGNED NOT NULL,
  FOREIGN KEY (owner) REFERENCES users(id) ON DELETE CASCADE,
  FOREIGN KEY (project_id) REFERENCES project(id) ON DELETE CASCADE,
  FOREIGN KEY (account_id) REFERENCES account(id) ON DELETE CASCADE
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;

CREATE TABLE IF NOT EXISTS session_refueling (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  owner INT UNSIGNED NOT NULL,
  refueling TINYINT UNSIGNED NOT NULL,
  expired_at DATETIME,
  created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY (owner) REFERENCES users(id) ON DELETE CASCADE
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;

CREATE TABLE IF NOT EXISTS session_token (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  owner INT UNSIGNED NOT NULL,
  token CHAR(24) NOT NULL,
  created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY (owner) REFERENCES users(id) ON DELETE CASCADE
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;


CREATE TABLE IF NOT EXISTS daily_online_time (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  account_id INT UNSIGNED NOT NULL,
  record_date DATE NOT NULL,
  online_time INT UNSIGNED NOT NULL DEFAULT 0,
  UNIQUE KEY (account_id, record_date),
  FOREIGN KEY (account_id) REFERENCES account(id) ON DELETE CASCADE
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;

CREATE TABLE IF NOT EXISTS monthly_online_time (
  id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  account_id INT UNSIGNED NOT NULL,
  record_date DATE NOT NULL,
  online_time INT UNSIGNED NOT NULL,
  UNIQUE KEY (account_id, record_date),
  FOREIGN KEY (account_id) REFERENCES account(id) ON DELETE CASCADE
)ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;



-- 设置分隔符
DELIMITER //


DROP EVENT IF EXISTS move_daily_to_monthly;
CREATE EVENT IF NOT EXISTS move_daily_to_monthly
ON SCHEDULE EVERY 1 DAY
STARTS '2024-10-18 00:10:00'  -- 设置为每天午夜执行
DO
BEGIN
    -- 将当天的数据从 daily_online_time 移动到 monthly_online_time
    INSERT INTO monthly_online_time (account_id, record_date, online_time)
    SELECT account_id, record_date, online_time
    FROM daily_online_time
    WHERE record_date = CURDATE() - INTERVAL 1 DAY;

    -- 删除 daily_online_time 中已移动的数据
    DELETE FROM daily_online_time WHERE record_date = DATE_SUB(CURDATE(), INTERVAL 1 DAY);

    -- 清理 monthly_online_time 中超过一个月的数据
    DELETE FROM monthly_online_time WHERE record_date < DATE_SUB(CURDATE(), INTERVAL 1 MONTH);
END;
//

-- 清理过期的 session_token
DROP EVENT IF EXISTS clean_expired_session_token;
CREATE EVENT IF NOT EXISTS clean_expired_session_token
ON SCHEDULE EVERY 1 DAY
STARTS '2024-10-18 00:20:00'  -- 设置为每天午夜执行
DO
BEGIN
    DELETE FROM session_token WHERE created_at < DATE_SUB(NOW(), INTERVAL 10 DAY);
END;
//


-- 设置默认的 refueling 过期时间
DROP TRIGGER IF EXISTS set_default_refueling_expired_at;

CREATE TRIGGER set_default_refueling_expired_at
BEFORE INSERT ON session_refueling
FOR EACH ROW
BEGIN 
  IF NEW.expired_at IS NULL THEN
    SET NEW.expired_at = DATE_ADD(NEW.created_at, INTERVAL 30 DAY);
  END IF;
END;
//

-- 设置新注册用户的 vip 过期时间
DROP TRIGGER IF EXISTS set_new_account_vip_expired_at;

CREATE TRIGGER set_new_account_vip_expired_at
BEFORE INSERT ON users
FOR EACH ROW
BEGIN 
  IF NEW.role = 1 THEN
    SET NEW.vip_expired_at = DATE_ADD(NEW.created_at, INTERVAL 90 DAY);
    SET NEW.role = 2;
  ELSEIF NEW.role = 0 THEN
    SET NEW.session_limit = 60000;
  END IF;
END;
//

-- 恢复默认分隔符
DELIMITER ;

