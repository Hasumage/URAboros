#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "URAborosApiTypes.h"
#include "URAborosApiClientSubsystem.generated.h"

UCLASS(BlueprintType, Config = Game)
class URABOROS_API UURAborosApiClientSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UPROPERTY(BlueprintAssignable, Category = "URAboros|API")
	FURAborosBossResult OnBossLoaded;

	UPROPERTY(BlueprintAssignable, Category = "URAboros|API")
	FURAborosPlayerResult OnPlayerRegistered;

	UPROPERTY(BlueprintAssignable, Category = "URAboros|API")
	FURAborosSacrificeResult OnSacrificeSubmitted;

	UPROPERTY(BlueprintAssignable, Category = "URAboros|API")
	FURAborosLeaderboardResult OnLeaderboardLoaded;

	UPROPERTY(BlueprintAssignable, Category = "URAboros|API")
	FURAborosApiErrorResult OnApiError;

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void SetApiBaseUrl(const FString& InApiBaseUrl);

	UFUNCTION(BlueprintPure, Category = "URAboros|API")
	FString GetApiBaseUrl() const;

	UFUNCTION(BlueprintPure, Category = "URAboros|API")
	bool IsSacrificeInFlight() const;

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void GetBoss();

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void RegisterPlayer(const FString& PlayerName);

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void SubmitSacrifice(const FString& PlayerName, int32 Damage, int32 Level, int32 RunSeconds);

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void SubmitSacrificeWithMatchId(const FString& PlayerName, int32 Damage, int32 Level, int32 RunSeconds, const FString& MatchId);

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void SubmitMonsterKills(const FString& PlayerName, int32 Kills, int32 Level, int32 RunSeconds);

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void SubmitMonsterKillsWithMatchId(const FString& PlayerName, int32 Kills, int32 Level, int32 RunSeconds, const FString& MatchId);

	UFUNCTION(BlueprintCallable, Category = "URAboros|API")
	void GetLeaderboard();

private:
	UPROPERTY(Config)
	FString ApiBaseUrl = TEXT("http://uraboros.user9317.royal-hosting.top");

	bool bSacrificeInFlight = false;

	FString NormalizeApiBaseUrl(const FString& InApiBaseUrl) const;
	FString BuildUrl(const FString& Action) const;
	FString BuildMatchId() const;
	void BroadcastError(const FString& Action, int32 HttpStatus, const FString& ErrorMessage);
	void SendGet(const FString& Action, TFunction<void(bool, const TSharedPtr<FJsonObject>&)> Handler);
	void SendPost(const FString& Action, const TSharedPtr<FJsonObject>& Body, TFunction<void(bool, const TSharedPtr<FJsonObject>&)> Handler);

	static bool IsOkResponse(const TSharedPtr<FJsonObject>& Root);
	static FString GetJsonString(const TSharedPtr<FJsonObject>& Object, const FString& FieldName);
	static int32 GetJsonInt(const TSharedPtr<FJsonObject>& Object, const FString& FieldName);
	static int64 GetJsonInt64(const TSharedPtr<FJsonObject>& Object, const FString& FieldName);
	static FURAborosBossState ParseBoss(const TSharedPtr<FJsonObject>& Object);
	static FURAborosPlayerState ParsePlayer(const TSharedPtr<FJsonObject>& Object);
	static TArray<FURAborosLeaderboardRow> ParseRows(const TArray<TSharedPtr<FJsonValue>>* Values);
};
