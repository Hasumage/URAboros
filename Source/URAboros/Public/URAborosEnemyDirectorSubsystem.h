#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "URAborosEnemyDirectorSubsystem.generated.h"

class AURAborosGeoEnemy;
class UURAborosRunStateComponent;

UCLASS()
class URABOROS_API UURAborosEnemyDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	int32 MaxWaves = 5;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	int32 FirstWaveEnemyCount = 4;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	int32 EnemiesAddedPerWave = 2;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	int32 MaxAliveBase = 3;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	float SpawnInterval = 1.25f;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	float UpgradeChoiceSeconds = 20.0f;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	float SpawnRadius = 1150.0f;

	UPROPERTY(EditAnywhere, Category="URAboros|Enemies")
	float SpawnHeight = 260.0f;

	UFUNCTION(BlueprintCallable, Category="URAboros|Enemies")
	void FinishUpgradeChoiceWait();

	UFUNCTION(BlueprintPure, Category="URAboros|Enemies")
	float GetUpgradeChoiceTimeRemaining() const;

private:
	UPROPERTY()
	TObjectPtr<UURAborosRunStateComponent> RunState;

	UPROPERTY()
	TSubclassOf<AActor> SkeletonEnemyClass;

	TArray<TWeakObjectPtr<AActor>> ActiveEnemies;

	bool bStarted = false;
	bool bWaitingForUpgradeChoice = false;
	float SpawnDelay = 0.35f;
	float SpawnTimer = 0.0f;
	float UpgradeChoiceTimeRemaining = 0.0f;
	int32 CurrentWave = 0;
	int32 SpawnedInWave = 0;
	int32 TargetCountForWave = 0;

	bool ShouldRunInWorld() const;
	void ResolveRunState();
	void StartNextWave();
	void TickWave(float DeltaTime);
	void TickSkeletonMovement(float DeltaTime);
	void TickSkeletonDeaths();
	void CleanupActiveEnemies();
	void SpawnWaveEnemy();
	void ConfigureSpawnedEnemy(AActor* EnemyActor, bool bSkeleton);
	void KillActiveEnemies();
	bool TryReadEnemyHealth(AActor* EnemyActor, float& OutHealth) const;
	void SpawnXPAtLocation(const FVector& Location, int32 XPAmount);

	UFUNCTION()
	void HandlePlayerLevelUp(int32 NewLevel);
};
