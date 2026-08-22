# URAboros API Test Scene

Create a test map at:

`/Game/URAboros/Maps/L_Test_API`

Create a widget at:

`/Game/URAboros/UI/Widgets/WBP_API_Test`

## Widget Variables

- `PlayerNameTextBox`
- `DamageSpinBox`
- `LevelSpinBox`
- `RunSecondsSpinBox`
- `BossHpText`
- `BossTotalDamageText`
- `SingleMatchLeaderboardText`
- `LifetimeLeaderboardText`
- `StatusText`

## Buttons

- `RefreshBossButton`
- `RegisterPlayerButton`
- `SacrificeButton`
- `RefreshLeaderboardButton`

## Flow

On widget construct:

1. Get Game Instance Subsystem `URAborosApiClientSubsystem`.
2. Set API Base URL to the deployed API folder URL.
3. Bind result events:
   - `OnBossLoaded`
   - `OnPlayerRegistered`
   - `OnSacrificeSubmitted`
   - `OnLeaderboardLoaded`
4. Call `GetBoss`.
5. Call `GetLeaderboard`.

Refresh boss:

1. Call `GetBoss`.
2. Update HP text from returned `CurrentHp / MaxHp`.

Register player:

1. Read `PlayerNameTextBox`.
2. Call `RegisterPlayer`.
3. Show returned player stats.

Sacrifice:

1. Read player name.
2. Read damage, level, run seconds.
3. Generate a match id, or leave empty and let the API create it.
4. Call `SacrificeProgress`.
5. Update boss HP and both leaderboards.

Leaderboard:

1. Call `GetLeaderboard`.
2. Fill two text blocks:
   - best single match damage
   - lifetime total damage

Expected smoke test:

1. Open `L_Test_API`.
2. Type `Tester`.
3. Type damage `100`.
4. Press sacrifice.
5. Boss HP changes from `1000000` to `999900`.
6. Restart scene.
7. Boss HP still loads as `999900`.
