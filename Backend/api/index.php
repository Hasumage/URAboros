<?php

$configPath = __DIR__ . '/config.php';
if (!is_file($configPath)) {
    $configPath = __DIR__ . '/config.example.php';
}
$config = require $configPath;

header('Content-Type: application/json; charset=utf-8');
header('Access-Control-Allow-Origin: ' . (isset($config['cors_origin']) ? $config['cors_origin'] : '*'));
header('Access-Control-Allow-Headers: Content-Type');
header('Access-Control-Allow-Methods: GET, POST, OPTIONS');

if ($_SERVER['REQUEST_METHOD'] === 'OPTIONS') {
    http_response_code(204);
    exit;
}

function respond($data, $status = 200)
{
    http_response_code($status);
    echo json_encode($data, JSON_UNESCAPED_UNICODE);
    exit;
}

function read_json()
{
    $raw = file_get_contents('php://input');
    if ($raw === false || trim($raw) === '') {
        return array();
    }
    $data = json_decode($raw, true);
    if (!is_array($data)) {
        respond(['ok' => false, 'error' => 'invalid_json'], 400);
    }
    return $data;
}

function clean_name($value)
{
    $name = trim((string)$value);
    $name = preg_replace('/\s+/u', ' ', $name);
    if ($name === '' || strlen($name) > 64) {
        respond(['ok' => false, 'error' => 'bad_player_name'], 400);
    }
    return $name;
}

function uint_value($value, $max = 1000000)
{
    if (!is_numeric($value)) {
        return 0;
    }
    $number = (int)$value;
    if ($number < 0) {
        return 0;
    }
    return min($number, $max);
}

function new_match_id()
{
    if (function_exists('random_bytes')) {
        return bin2hex(random_bytes(16));
    }
    if (function_exists('openssl_random_pseudo_bytes')) {
        return bin2hex(openssl_random_pseudo_bytes(16));
    }
    return sha1(uniqid('', true) . mt_rand());
}

function boss_response($row)
{
    if (!$row) {
        return null;
    }

    $row['target_kills'] = isset($row['max_hp']) ? (int)$row['max_hp'] : 0;
    $row['remaining_kills'] = isset($row['current_hp']) ? (int)$row['current_hp'] : 0;
    $row['total_kills'] = isset($row['total_damage']) ? (int)$row['total_damage'] : 0;
    return $row;
}

function player_response($row)
{
    if (!$row) {
        return null;
    }

    $row['total_kills'] = isset($row['total_damage']) ? (int)$row['total_damage'] : 0;
    $row['best_match_kills'] = isset($row['best_match_damage']) ? (int)$row['best_match_damage'] : 0;
    $row['run_count'] = isset($row['sacrifice_count']) ? (int)$row['sacrifice_count'] : 0;
    return $row;
}

try {
    $dsn = sprintf(
        'mysql:host=%s;port=%d;dbname=%s;charset=utf8mb4',
        $config['db_host'],
        (int)$config['db_port'],
        $config['db_name']
    );
    $pdo = new PDO($dsn, $config['db_user'], $config['db_pass'], [
        PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION,
        PDO::ATTR_DEFAULT_FETCH_MODE => PDO::FETCH_ASSOC,
    ]);
} catch (Exception $e) {
    respond(['ok' => false, 'error' => 'db_connection_failed'], 500);
}

$action = isset($_GET['action']) ? $_GET['action'] : '';
$method = $_SERVER['REQUEST_METHOD'];

try {
    if ($method === 'GET' && $action === 'boss') {
        $row = $pdo->query('SELECT boss_key, display_name, max_hp, current_hp, total_damage, is_defeated, defeated_at FROM boss_state WHERE id = 1')->fetch();
        respond(['ok' => true, 'boss' => boss_response($row)]);
    }

    if ($method === 'GET' && $action === 'leaderboard') {
        $single = $pdo->query('SELECT player_name, best_match_damage AS damage, best_match_damage AS kills FROM players ORDER BY best_match_damage DESC, last_seen_at ASC LIMIT 10')->fetchAll();
        $total = $pdo->query('SELECT player_name, total_damage AS damage, total_damage AS kills FROM players ORDER BY total_damage DESC, last_seen_at ASC LIMIT 10')->fetchAll();
        respond(['ok' => true, 'single_match' => $single, 'lifetime' => $total]);
    }

    if ($method === 'POST' && $action === 'players') {
        $body = read_json();
        $name = clean_name(isset($body['player_name']) ? $body['player_name'] : '');
        $stmt = $pdo->prepare(
            'INSERT INTO players (player_name, created_at, last_seen_at)
             VALUES (?, UTC_TIMESTAMP(), UTC_TIMESTAMP())
             ON DUPLICATE KEY UPDATE last_seen_at = UTC_TIMESTAMP()'
        );
        $stmt->execute([$name]);
        $stmt = $pdo->prepare('SELECT id, player_name, total_damage, best_match_damage, sacrifice_count FROM players WHERE player_name = ?');
        $stmt->execute([$name]);
        respond(['ok' => true, 'player' => player_response($stmt->fetch())]);
    }

    if ($method === 'POST' && $action === 'sacrifice') {
        $body = read_json();
        $name = clean_name(isset($body['player_name']) ? $body['player_name'] : '');
        $kills = uint_value(isset($body['kills']) ? $body['kills'] : (isset($body['damage']) ? $body['damage'] : 0), 1000000);
        $level = uint_value(isset($body['level']) ? $body['level'] : 0, 1000000);
        $runSeconds = uint_value(isset($body['run_seconds']) ? $body['run_seconds'] : 0, 86400);
        $matchId = trim((string)(isset($body['match_id']) ? $body['match_id'] : ''));
        if ($matchId === '') {
            $matchId = new_match_id();
        }
        $note = substr(trim((string)(isset($body['client_note']) ? $body['client_note'] : '')), 0, 255);

        if ($kills <= 0) {
            respond(['ok' => false, 'error' => 'bad_kills'], 400);
        }

        $pdo->beginTransaction();

        $stmt = $pdo->prepare(
            'INSERT INTO players (player_name, created_at, last_seen_at)
             VALUES (?, UTC_TIMESTAMP(), UTC_TIMESTAMP())
             ON DUPLICATE KEY UPDATE last_seen_at = UTC_TIMESTAMP()'
        );
        $stmt->execute([$name]);

        $stmt = $pdo->prepare('SELECT id FROM players WHERE player_name = ? FOR UPDATE');
        $stmt->execute([$name]);
        $player = $stmt->fetch();

        $stmt = $pdo->prepare(
            'INSERT INTO damage_events (player_id, player_name, match_id, damage, level_value, run_seconds, client_note, created_at)
             VALUES (?, ?, ?, ?, ?, ?, ?, UTC_TIMESTAMP())'
        );
        $stmt->execute([(int)$player['id'], $name, $matchId, $kills, $level, $runSeconds, $note]);

        $stmt = $pdo->prepare(
            'UPDATE players
             SET total_damage = total_damage + ?,
                 best_match_damage = GREATEST(best_match_damage, ?),
                 sacrifice_count = sacrifice_count + 1,
                 last_seen_at = UTC_TIMESTAMP()
             WHERE id = ?'
        );
        $stmt->execute([$kills, $kills, (int)$player['id']]);

        $stmt = $pdo->prepare(
            'UPDATE boss_state
             SET current_hp = IF(current_hp > ?, current_hp - ?, 0),
                 total_damage = total_damage + ?,
                 is_defeated = IF(current_hp > ? AND current_hp - ? > 0, 0, 1),
                 defeated_at = IF(current_hp > ? AND current_hp - ? <= 0 AND defeated_at IS NULL, UTC_TIMESTAMP(), defeated_at),
                 updated_at = UTC_TIMESTAMP()
             WHERE id = 1'
        );
        $stmt->execute([$kills, $kills, $kills, $kills, $kills, $kills, $kills]);

        $boss = $pdo->query('SELECT boss_key, display_name, max_hp, current_hp, total_damage, is_defeated, defeated_at FROM boss_state WHERE id = 1')->fetch();
        $stmt = $pdo->prepare('SELECT id, player_name, total_damage, best_match_damage, sacrifice_count FROM players WHERE id = ?');
        $stmt->execute([(int)$player['id']]);
        $playerState = $stmt->fetch();

        $pdo->commit();
        respond(['ok' => true, 'boss' => boss_response($boss), 'player' => player_response($playerState), 'match_id' => $matchId]);
    }

    if ($method === 'POST' && $action === 'admin_delete_player') {
        $body = read_json();
        $name = clean_name(isset($body['player_name']) ? $body['player_name'] : '');
        $stmt = $pdo->prepare('DELETE FROM players WHERE player_name = ?');
        $stmt->execute([$name]);
        respond(['ok' => true, 'deleted' => $stmt->rowCount()]);
    }

    if ($method === 'POST' && $action === 'admin_reset_boss') {
        $pdo->exec(
            'UPDATE boss_state
             SET current_hp = max_hp,
                 total_damage = 0,
                 is_defeated = 0,
                 defeated_at = NULL,
                 updated_at = UTC_TIMESTAMP()
             WHERE id = 1'
        );
        respond(['ok' => true]);
    }

    respond(['ok' => false, 'error' => 'not_found'], 404);
} catch (Exception $e) {
    if ($pdo->inTransaction()) {
        $pdo->rollBack();
    }
    respond(['ok' => false, 'error' => 'server_error'], 500);
}
