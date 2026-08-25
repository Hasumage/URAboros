SET NAMES utf8mb4;
SET time_zone = '+00:00';

CREATE TABLE IF NOT EXISTS boss_state (
  id TINYINT UNSIGNED NOT NULL,
  boss_key VARCHAR(64) NOT NULL,
  display_name VARCHAR(128) NOT NULL,
  -- Compatibility names: max_hp/current_hp now mean target/remaining monsters.
  max_hp INT UNSIGNED NOT NULL,
  current_hp INT UNSIGNED NOT NULL,
  -- Compatibility name: total_damage now means total destroyed monsters.
  total_damage BIGINT UNSIGNED NOT NULL DEFAULT 0,
  is_defeated TINYINT(1) NOT NULL DEFAULT 0,
  defeated_at DATETIME NULL,
  created_at DATETIME NOT NULL,
  updated_at DATETIME NOT NULL,
  PRIMARY KEY (id),
  UNIQUE KEY uq_boss_key (boss_key)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS players (
  id INT UNSIGNED NOT NULL AUTO_INCREMENT,
  player_name VARCHAR(32) NOT NULL,
  -- Compatibility names: damage columns now store destroyed monster counts.
  total_damage BIGINT UNSIGNED NOT NULL DEFAULT 0,
  best_match_damage INT UNSIGNED NOT NULL DEFAULT 0,
  sacrifice_count INT UNSIGNED NOT NULL DEFAULT 0,
  created_at DATETIME NOT NULL,
  last_seen_at DATETIME NOT NULL,
  PRIMARY KEY (id),
  UNIQUE KEY uq_player_name (player_name),
  KEY idx_total_damage (total_damage),
  KEY idx_best_match_damage (best_match_damage)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS damage_events (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  player_id INT UNSIGNED NOT NULL,
  player_name VARCHAR(32) NOT NULL,
  match_id VARCHAR(64) NOT NULL,
  -- Compatibility name: damage now stores destroyed monsters in this run.
  damage INT UNSIGNED NOT NULL,
  level_value INT UNSIGNED NOT NULL DEFAULT 0,
  run_seconds INT UNSIGNED NOT NULL DEFAULT 0,
  client_note VARCHAR(255) NULL,
  created_at DATETIME NOT NULL,
  PRIMARY KEY (id),
  KEY idx_player_created (player_id, created_at),
  KEY idx_damage (damage),
  KEY idx_match_id (match_id),
  CONSTRAINT fk_damage_player
    FOREIGN KEY (player_id) REFERENCES players(id)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO boss_state (
  id,
  boss_key,
  display_name,
  max_hp,
  current_hp,
  total_damage,
  is_defeated,
  defeated_at,
  created_at,
  updated_at
) VALUES (
  1,
  'main_boss',
  'URAboros',
  1000000,
  1000000,
  0,
  0,
  NULL,
  UTC_TIMESTAMP(),
  UTC_TIMESTAMP()
) ON DUPLICATE KEY UPDATE
  display_name = VALUES(display_name),
  max_hp = VALUES(max_hp),
  updated_at = UTC_TIMESTAMP();
