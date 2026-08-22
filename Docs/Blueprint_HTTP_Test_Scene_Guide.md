# Инструкция: тестовая сцена HTTP API URAboros

Эта схема оставляет игру на Blueprint, а C++ использует только для HTTP-запросов, JSON и синхронизации состояния с сервером.

Главная идея: **Blueprint не считает HP босса сам**. После каждого действия Blueprint берет актуальное состояние босса из ответа сервера. Так не будет рассинхрона, если несколько игроков почти одновременно отправят урон.

## 1. Один раз собрать C++

Сейчас проект уже переведен в C++-проект через модуль `Qubismo`.

Перед созданием Blueprint-нод нужно один раз собрать проект:

1. Закрой Unreal Editor.
2. Убедись, что установлен Visual Studio 2022 с C++ toolchain:
   - `Desktop development with C++`
   - `MSVC Build Tools v14.50` или минимум `v14.38`
   - Windows SDK
3. Нажми правой кнопкой по `Trust_Fall.uproject`.
4. Выбери `Generate Visual Studio project files`.
5. Открой сгенерированный `.sln`.
6. Выбери конфигурацию:
   - `Development Editor`
   - `Win64`
7. Собери проект `Trust_FallEditor`.
8. Открой проект в Unreal Editor.

После этого в Blueprint появится subsystem:

`URAborosApiClientSubsystem`

## 2. Что уже настроено в C++

API URL уже прописан в:

`Config/DefaultGame.ini`

Текущий адрес:

`http://uraboros.user9317.royal-hosting.top`

В Blueprint будут доступны функции:

- `Get Boss`
- `Register Player`
- `Submit Sacrifice`
- `Submit Sacrifice With Match Id`
- `Get Leaderboard`
- `Is Sacrifice In Flight`

И события:

- `OnBossLoaded`
- `OnPlayerRegistered`
- `OnSacrificeSubmitted`
- `OnLeaderboardLoaded`
- `OnApiError`

## 3. Создать тестовую карту

В Unreal Editor создай новую карту:

`/Game/URAboros/Maps/L_API_Test`

Сразу сохрани ее.

Карта может быть пустой. Для теста нам нужен только UI.

## 4. Создать Widget Blueprint

Создай Widget Blueprint:

`/Game/URAboros/UI/Widgets/WBP_API_Test`

Внутри виджета сделай простой интерфейс.

Нужные элементы:

- `EditableTextBox` с именем `PlayerNameInput`
- `SpinBox` с именем `DamageInput`
- `SpinBox` с именем `LevelInput`
- `SpinBox` с именем `RunSecondsInput`
- `Button` с именем `RegisterButton`
- `Button` с именем `RefreshBossButton`
- `Button` с именем `SacrificeButton`
- `Button` с именем `RefreshLeaderboardButton`
- `TextBlock` с именем `BossHpText`
- `TextBlock` с именем `PlayerStatsText`
- `TextBlock` с именем `SingleMatchLeaderboardText`
- `TextBlock` с именем `LifetimeLeaderboardText`
- `TextBlock` с именем `StatusText`

Рекомендуемые значения по умолчанию:

- `PlayerNameInput`: `Tester`
- `DamageInput`: `100`
- `LevelInput`: `1`
- `RunSecondsInput`: `10`

Тексты на кнопках:

- `RegisterButton`: `Register`
- `RefreshBossButton`: `Refresh Boss`
- `SacrificeButton`: `Sacrifice`
- `RefreshLeaderboardButton`: `Refresh Leaderboard`

## 5. Добавить виджет на карту

Открой `L_API_Test`.

Открой `Level Blueprint`.

На `Event BeginPlay` сделай цепочку:

1. `Create Widget`
   - Class: `WBP_API_Test`
2. `Add to Viewport`
3. `Get Player Controller`
4. `Set Show Mouse Cursor`
   - значение: `true`
5. `Set Input Mode UI Only`
   - Player Controller: тот же `Get Player Controller`
   - In Widget to Focus: созданный `WBP_API_Test`

Теперь при запуске карты сразу появится тестовый интерфейс.

## 6. Получить API subsystem в виджете

Открой Graph у `WBP_API_Test`.

На `Event Construct`:

1. Добавь ноду `Get Game Instance`.
2. Из нее вытяни `Get Subsystem`.
3. В Class выбери:
   `URAborosApiClientSubsystem`
4. Return Value сохрани в переменную:
   `ApiSubsystem`

Теперь все HTTP-функции дергаем через `ApiSubsystem`.

## 7. Привязать события API

Там же, на `Event Construct`, после получения `ApiSubsystem`, привяжи события:

1. `Bind Event to OnBossLoaded`
2. `Bind Event to OnPlayerRegistered`
3. `Bind Event to OnSacrificeSubmitted`
4. `Bind Event to OnLeaderboardLoaded`
5. `Bind Event to OnApiError`

Для каждого создай Custom Event:

- `HandleBossLoaded`
- `HandlePlayerRegistered`
- `HandleSacrificeSubmitted`
- `HandleLeaderboardLoaded`
- `HandleApiError`

После биндов вызови:

1. `ApiSubsystem -> Get Boss`
2. `ApiSubsystem -> Get Leaderboard`

Так интерфейс сразу покажет актуальное HP босса и лидерборды.

## 8. Кнопка Register

На `RegisterButton -> OnClicked`:

1. Возьми текст из `PlayerNameInput`.
2. Конвертируй `Text` в `String`.
3. Вызови:
   `ApiSubsystem -> Register Player`
4. Передай туда имя игрока.
5. В `StatusText` поставь:
   `Регистрация игрока...`

В `HandlePlayerRegistered`:

Если `bSuccess = true`, обнови `PlayerStatsText`:

`Имя: {PlayerName} | Всего: {TotalDamage} | Лучший матч: {BestMatchDamage} | Жертв: {SacrificeCount}`

Если `bSuccess = false`, поставь в `StatusText`:

`Не удалось зарегистрировать игрока`

Важно: если разные игроки вводят одно и то же имя, сервер специально объединяет их в одного игрока. Это нормально для джема без пароля.

## 9. Кнопка Refresh Boss

На `RefreshBossButton -> OnClicked`:

1. Вызови:
   `ApiSubsystem -> Get Boss`
2. В `StatusText` поставь:
   `Загружаю босса...`

В `HandleBossLoaded`:

Если `bSuccess = true`, обнови `BossHpText`:

`URAboros HP: {CurrentHp} / {MaxHp} | Общий урон: {TotalDamage}`

Если `bIsDefeated = true`, можно показать:

`Босс повержен. Спасибо за игру.`

Если `bSuccess = false`, поставь:

`Не удалось загрузить босса`

## 10. Кнопка Sacrifice

На `SacrificeButton -> OnClicked`:

1. Вызови:
   `ApiSubsystem -> Is Sacrifice In Flight`
2. Если вернулось `true`:
   - поставь `StatusText`: `Урон уже отправляется...`
   - ничего больше не делай
3. Возьми имя из `PlayerNameInput`.
4. Возьми урон из `DamageInput`.
5. Возьми уровень из `LevelInput`.
6. Возьми время забега из `RunSecondsInput`.
7. Вызови:
   `ApiSubsystem -> Submit Sacrifice`
8. Передай:
   - PlayerName
   - Damage
   - Level
   - RunSeconds
9. Поставь `StatusText`:
   `Отправляю жертву...`
10. Отключи кнопку `SacrificeButton`, чтобы игрок не нажимал ее несколько раз подряд.

В `HandleSacrificeSubmitted`:

1. Включи кнопку `SacrificeButton` обратно.
2. Если `bSuccess = false`:
   - поставь `StatusText`: `Не удалось отправить урон`
   - остановись
3. Обнови `BossHpText` из возвращенного `Boss`.
4. Обнови `PlayerStatsText` из возвращенного `Player`.
5. Поставь `StatusText`:
   `Урон принят. MatchId: {MatchId}`
6. Вызови:
   `ApiSubsystem -> Get Leaderboard`

Важно: **не вычитай HP босса локально в Blueprint**. Не делай `CurrentHp - Damage` на клиенте. Всегда бери `CurrentHp` из ответа `OnSacrificeSubmitted`.

## 11. Кнопка Refresh Leaderboard

На `RefreshLeaderboardButton -> OnClicked`:

1. Вызови:
   `ApiSubsystem -> Get Leaderboard`
2. В `StatusText` поставь:
   `Загружаю лидерборд...`

В `HandleLeaderboardLoaded`:

Если `bSuccess = true`, заполни два текстовых блока:

- `SingleMatchLeaderboardText`
- `LifetimeLeaderboardText`

Формат строк:

`1. PlayerName - 500`

`SingleMatch` — лучший урон за один матч.

`Lifetime` — суммарный урон за все жизни.

Если `bSuccess = false`, поставь:

`Не удалось загрузить лидерборд`

## 12. Событие OnApiError

В `HandleApiError` поставь в `StatusText`:

`API ошибка: {Action} ({HttpStatus}) {ErrorMessage}`

Это нужно для быстрой отладки на джеме. Сразу будет видно, проблема в сети, URL, PHP, JSON или БД.

## 13. Проверка

1. Открой карту `L_API_Test`.
2. Нажми Play.
3. После загрузки должно показаться:
   `1000000 / 1000000`
4. Введи имя:
   `Tester`
5. Урон:
   `100`
6. Нажми `Sacrifice`.
7. HP босса должно стать:
   `999900 / 1000000`
8. Останови Play.
9. Запусти Play снова.
10. HP должен снова загрузиться с сервера как:
   `999900 / 1000000`

Если так произошло, значит HTTP, PHP, MySQL и Blueprint связка работают правильно.

## 14. Как вернуть босса на миллион после тестов

Для чистого состояния можно сбросить босса через admin API или phpMyAdmin.

Текущий admin endpoint уже есть в PHP API:

`POST /index.php?action=admin_reset_boss`

Но в финальной игре эти admin-действия лучше не вызывать из Blueprint.
