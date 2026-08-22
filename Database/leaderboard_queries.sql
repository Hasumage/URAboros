SET NAMES utf8mb4;

-- Boss state
SELECT boss_key, display_name, max_hp, current_hp, total_damage, is_defeated, defeated_at
FROM boss_state
WHERE id = 1;

-- Top single match damage
SELECT player_name, best_match_damage AS damage
FROM players
ORDER BY best_match_damage DESC, last_seen_at ASC
LIMIT 10;

-- Top lifetime damage
SELECT player_name, total_damage AS damage
FROM players
ORDER BY total_damage DESC, last_seen_at ASC
LIMIT 10;
