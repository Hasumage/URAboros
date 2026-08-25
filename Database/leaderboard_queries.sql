SET NAMES utf8mb4;

-- Monster goal state
-- Compatibility aliases: max_hp/current_hp/total_damage are target/remaining/total kills.
SELECT
  boss_key,
  display_name,
  max_hp AS target_kills,
  current_hp AS remaining_kills,
  total_damage AS total_kills,
  is_defeated,
  defeated_at
FROM boss_state
WHERE id = 1;

-- Top single run kills
SELECT player_name, best_match_damage AS kills
FROM players
ORDER BY best_match_damage DESC, last_seen_at ASC
LIMIT 10;

-- Top lifetime kills
SELECT player_name, total_damage AS kills
FROM players
ORDER BY total_damage DESC, last_seen_at ASC
LIMIT 10;
