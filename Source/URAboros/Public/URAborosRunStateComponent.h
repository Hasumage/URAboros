#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "URAborosRunStateComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FURAborosRunStateChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FURAborosRunGameOver);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FURAborosRunLevelUp, int32, NewLevel);

UCLASS(BlueprintType, Blueprintable, ClassGroup=(URAboros), meta=(BlueprintSpawnableComponent))
class URABOROS_API UURAborosRunStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UURAborosRunStateComponent();

	UPROPERTY(BlueprintAssignable, Category="URAboros|Run State")
	FURAborosRunStateChanged OnRunStateChanged;

	UPROPERTY(BlueprintAssignable, Category="URAboros|Run State")
	FURAborosRunGameOver OnGameOver;

	UPROPERTY(BlueprintAssignable, Category="URAboros|Run State")
	FURAborosRunLevelUp OnLevelUp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Progression", meta=(ClampMin="1", ClampMax="5"))
	int32 MaxLevel = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Progression", meta=(ClampMin="1"))
	int32 XPPerLevel = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Health", meta=(ClampMin="1"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Health", meta=(ClampMin="1"))
	int32 MaxLives = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Health", meta=(ClampMin="0"))
	float RespawnInvulnerabilitySeconds = 2.0f;

	UPROPERTY(BlueprintReadOnly, Category="URAboros|Progression")
	int32 CurrentLevel = 1;

	UPROPERTY(BlueprintReadOnly, Category="URAboros|Progression")
	int32 CurrentXP = 0;

	UPROPERTY(BlueprintReadOnly, Category="URAboros|Health")
	float CurrentHealth = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category="URAboros|Health")
	int32 CurrentLives = 3;

	UPROPERTY(BlueprintReadOnly, Category="URAboros|Run")
	bool bGameOver = false;

	UPROPERTY(BlueprintReadOnly, Category="URAboros|Health")
	bool bInvulnerable = false;

	UPROPERTY(BlueprintReadOnly, Category="URAboros|Run")
	int32 CurrentMonsterKills = 0;

	UFUNCTION(BlueprintCallable, Category="URAboros|Run State")
	void ResetRunState();

	UFUNCTION(BlueprintCallable, Category="URAboros|Progression")
	void AddExperience(int32 XPAmount);

	UFUNCTION(BlueprintCallable, Category="URAboros|Health")
	void ApplyDamage(float DamageAmount);

	UFUNCTION(BlueprintCallable, Category="URAboros|Health")
	void Heal(float HealAmount);

	UFUNCTION(BlueprintCallable, Category="URAboros|Run")
	void RegisterMonsterKill(int32 KillCount = 1);

	UFUNCTION(BlueprintPure, Category="URAboros|Progression")
	float GetXPPercent() const;

	UFUNCTION(BlueprintPure, Category="URAboros|Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category="URAboros|Progression")
	bool IsMaxLevel() const;

	UFUNCTION(BlueprintPure, Category="URAboros|Health")
	float GetInvulnerabilityPercent() const;

private:
	float InvulnerabilityTimeRemaining = 0.0f;
	FVector RespawnLocation = FVector::ZeroVector;
	bool bKillScoreSubmitted = false;

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void BroadcastChanged();
	void StartRespawnInvulnerability();
	void SubmitKillScoreToServer();
	FString ResolvePlayerName() const;
};
