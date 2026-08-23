# URAboros minimal API test UI

This test UI only needs the jam flow:

1. Show current boss HP automatically.
2. Enter player name and damage.
3. Send damage to the server.
4. Show leaderboard rows: name - damage.

## Required widgets in `WBP_ApiTest`

Create/keep only these widgets:

- `PlayerNameTextBox` - Text Box
- `DamageTextBox` - Text Box
- `SubmitSacrificeButton` - Button
- `BossTextBlock` - Text
- `SingleMatchLeaderboardTextBlock` - Text
- `StatusTextBlock` - Text

Visible text does not need to be typed manually. C++ fills labels/hints automatically:

- player field: `Имя игрока`
- damage field: `Урон`
- button: `Отправить урон`
- boss block: current HP after load
- leaderboard block: rows like `1. Player - 100`

## Optional widgets

These are not needed for the minimal jam test:

- `LevelTextBox`
- `RunSecondsTextBox`
- `RegisterPlayerButton`
- `RefreshBossButton`
- `RefreshLeaderboardButton`
- `PlayerTextBlock`
- `LifetimeLeaderboardTextBlock`

If they are absent, C++ uses safe defaults and still works.

## Add widget to map

In `L_ApiTest` Level Blueprint on `BeginPlay`:

1. `Create Widget`, class `WBP_ApiTest`.
2. `Add to Viewport`.
3. `Get Player Controller`.
4. `Set Show Mouse Cursor = true`.
5. `Set Input Mode Game and UI`.

Expected result:

- boss HP loads on play;
- type name and damage;
- click submit;
- boss HP and leaderboard refresh.
