# Blueprint-only progression system

## Где лежит

- `/Game/Blueprints/Progression/BP_PlayerProgressComponent` — опыт, уровень, итоговые бонусы игрока.
- `/Game/Blueprints/Progression/BP_UpgradeManagerComponent` — выбор карточек улучшений.
- `/Game/Blueprints/Progression/BP_XPDropperComponent` — компонент для моба: сколько опыта высыпать после смерти.
- `/Game/Blueprints/Pickups/BP_XPOrb` — подбираемая частица опыта.
- `/Game/UI/Progression/WBP_ProgressionHUD` — HUD для уровня/опыта.
- `/Game/UI/Progression/WBP_LevelUpChoice` — экран выбора карточки при новом уровне.
- `/Game/UI/Progression/WBP_UpgradeCard` — одна карточка улучшения.
- `Content/Data/Upgrades/upgrade_cards_seed.json` — стартовый пул карточек, чтобы было откуда брать идеи и значения.

## Логика игры

1. Моб умирает.
2. На мобе вызывается `BP_XPDropperComponent -> DropXP`.
3. Компонент спавнит несколько `BP_XPOrb` вокруг места смерти.
4. Игрок подбирает орб.
5. `BP_XPOrb -> Collect` находит `BP_PlayerProgressComponent` у игрока и вызывает `AddXP`.
6. `AddXP` увеличивает опыт.
7. Если опыта хватает, `HandleLevelUp` повышает уровень и вызывает `RequestUpgradeChoices`.
8. `BP_UpgradeManagerComponent -> RollUpgradeChoices` выбирает 3 разные карточки.
9. `WBP_LevelUpChoice` показывает карточки.
10. Игрок выбирает одну карточку.
11. `ApplyUpgradeById` применяет бонус в `BP_PlayerProgressComponent`.

## Как не залезать в механику пуль другого разработчика

Мы не меняем пулю напрямую. `BP_PlayerProgressComponent` просто хранит итоговые значения:

- `BulletDamageBonus`
- `ExtraBulletCount`
- `FireBulletLevel`
- `MoveSpeedBonus`
- `MaxHPBonus`

Когда разработчик пуль будет готов, он сможет читать эти значения с игрока и сам решать, как именно применять их к снарядам.

## Стартовые карточки

Сейчас заготовлены идеи:

- `bullet_damage_50` — +50 к урону пуль.
- `glass_cannon_80` — +80 к урону пуль, -20 к максимуму HP.
- `vital_caliber` — +25 к урону пуль и +25 к максимуму HP.
- `extra_bullet` — +1 дополнительная пуля.
- `fire_bullets` — +1 уровень поджигающих пуль.
- `runner_focus` — +60 к скорости движения, +15 к урону пуль.

## Следующий рабочий шаг

Открыть Blueprint-ассеты и заполнить графы функций. Каркас уже создан, поэтому дальше нужно не создавать архитектуру с нуля, а прокинуть узлы внутри этих функций.
