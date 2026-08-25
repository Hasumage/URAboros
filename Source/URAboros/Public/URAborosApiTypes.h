#pragma once

#include "CoreMinimal.h"
#include "URAborosApiTypes.generated.h"

USTRUCT(BlueprintType)
struct FURAborosBossState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	FString BossKey;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 MaxHp = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 CurrentHp = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int64 TotalDamage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 TargetKills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 RemainingKills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int64 TotalKills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	bool bIsDefeated = false;
};

USTRUCT(BlueprintType)
struct FURAborosPlayerState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 Id = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	FString PlayerName;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int64 TotalDamage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 BestMatchDamage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 SacrificeCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int64 TotalKills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 BestMatchKills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int32 RunCount = 0;
};

USTRUCT(BlueprintType)
struct FURAborosLeaderboardRow
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	FString PlayerName;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int64 Damage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	int64 Kills = 0;
};

USTRUCT(BlueprintType)
struct FURAborosLeaderboard
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	TArray<FURAborosLeaderboardRow> SingleMatch;

	UPROPERTY(BlueprintReadOnly, Category = "URAboros|API")
	TArray<FURAborosLeaderboardRow> Lifetime;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FURAborosBossResult, bool, bSuccess, FURAborosBossState, Boss);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FURAborosPlayerResult, bool, bSuccess, FURAborosPlayerState, Player);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FURAborosSacrificeResult, bool, bSuccess, FURAborosBossState, Boss, FURAborosPlayerState, Player, FString, MatchId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FURAborosLeaderboardResult, bool, bSuccess, FURAborosLeaderboard, Leaderboard);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FURAborosApiErrorResult, FString, Action, int32, HttpStatus, FString, ErrorMessage);
