#include "URAborosEnemyDirectorSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "URAborosGeoEnemy.h"
#include "URAborosRunStateComponent.h"
#include "URAborosXPOrb.h"

void UURAborosEnemyDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	bStarted = false;
	bWaitingForUpgradeChoice = false;
	SpawnDelay = 0.35f;
	SpawnTimer = 0.0f;
	UpgradeChoiceTimeRemaining = 0.0f;
	CurrentWave = 0;
	SpawnedInWave = 0;
	TargetCountForWave = 0;
	ActiveEnemies.Reset();
	SkeletonEnemyClass = StaticLoadClass(AActor::StaticClass(), nullptr, TEXT("/Game/Enemy/Blueprints/BP_EnemySkeleton.BP_EnemySkeleton_C"));
	ResolveRunState();
}

void UURAborosEnemyDirectorSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!ShouldRunInWorld())
	{
		return;
	}

	if (!RunState)
	{
		ResolveRunState();
	}

	if (!bStarted)
	{
		SpawnDelay -= DeltaTime;
		if (SpawnDelay <= 0.0f)
		{
			bStarted = true;
			StartNextWave();
		}
		return;
	}

	CleanupActiveEnemies();
	TickSkeletonMovement(DeltaTime);
	TickSkeletonDeaths();

	if (bWaitingForUpgradeChoice)
	{
		UpgradeChoiceTimeRemaining = FMath::Max(0.0f, UpgradeChoiceTimeRemaining - DeltaTime);
		if (UpgradeChoiceTimeRemaining <= 0.0f)
		{
			FinishUpgradeChoiceWait();
		}
		return;
	}

	TickWave(DeltaTime);
}

TStatId UURAborosEnemyDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UURAborosEnemyDirectorSubsystem, STATGROUP_Tickables);
}

bool UURAborosEnemyDirectorSubsystem::IsTickable() const
{
	return true;
}

void UURAborosEnemyDirectorSubsystem::FinishUpgradeChoiceWait()
{
	if (!bWaitingForUpgradeChoice)
	{
		return;
	}

	bWaitingForUpgradeChoice = false;
	UpgradeChoiceTimeRemaining = 0.0f;
	StartNextWave();
}

float UURAborosEnemyDirectorSubsystem::GetUpgradeChoiceTimeRemaining() const
{
	return UpgradeChoiceTimeRemaining;
}

bool UURAborosEnemyDirectorSubsystem::ShouldRunInWorld() const
{
	const UWorld* World = GetWorld();
	if (!World || World->IsPreviewWorld())
	{
		return false;
	}

	const FString MapName = World->GetMapName();
	return MapName.Contains(TEXT("Lvl_GameArena")) || MapName.Contains(TEXT("Lvl_ThirdPerson")) || MapName.Contains(TEXT("Lvl_Test_02"));
}

void UURAborosEnemyDirectorSubsystem::ResolveRunState()
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}

	RunState = PlayerPawn->FindComponentByClass<UURAborosRunStateComponent>();
	if (RunState)
	{
		RunState->OnLevelUp.RemoveDynamic(this, &UURAborosEnemyDirectorSubsystem::HandlePlayerLevelUp);
		RunState->OnLevelUp.AddDynamic(this, &UURAborosEnemyDirectorSubsystem::HandlePlayerLevelUp);
	}
}

void UURAborosEnemyDirectorSubsystem::StartNextWave()
{
	if (CurrentWave >= MaxWaves)
	{
		return;
	}

	CurrentWave++;
	SpawnedInWave = 0;
	SpawnTimer = 0.0f;
	TargetCountForWave = FirstWaveEnemyCount + (CurrentWave - 1) * EnemiesAddedPerWave;
}

void UURAborosEnemyDirectorSubsystem::TickWave(float DeltaTime)
{
	if (CurrentWave <= 0 || CurrentWave > MaxWaves || SpawnedInWave >= TargetCountForWave)
	{
		return;
	}

	const int32 MaxAliveThisWave = MaxAliveBase + CurrentWave - 1;
	if (ActiveEnemies.Num() >= MaxAliveThisWave)
	{
		return;
	}

	SpawnTimer -= DeltaTime;
	if (SpawnTimer <= 0.0f)
	{
		SpawnWaveEnemy();
		SpawnTimer = SpawnInterval;
	}
}

void UURAborosEnemyDirectorSubsystem::TickSkeletonMovement(float DeltaTime)
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}

	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	for (const TWeakObjectPtr<AActor>& EnemyPtr : ActiveEnemies)
	{
		AActor* Enemy = EnemyPtr.Get();
		if (!Enemy || !Enemy->ActorHasTag(TEXT("URAborosSkeletonEnemy")))
		{
			continue;
		}

		FVector ToPlayer = PlayerLocation - Enemy->GetActorLocation();
		ToPlayer.Z = 0.0f;
		if (ToPlayer.IsNearlyZero())
		{
			continue;
		}

		const FVector Desired = Enemy->GetActorLocation() + ToPlayer.GetSafeNormal() * 260.0f * DeltaTime;
		Enemy->SetActorLocation(Desired, true);
		Enemy->SetActorRotation(ToPlayer.Rotation());
	}
}

void UURAborosEnemyDirectorSubsystem::TickSkeletonDeaths()
{
	for (int32 Index = ActiveEnemies.Num() - 1; Index >= 0; --Index)
	{
		AActor* Enemy = ActiveEnemies[Index].Get();
		if (!Enemy || !Enemy->ActorHasTag(TEXT("URAborosSkeletonEnemy")))
		{
			continue;
		}

		float Health = 1.0f;
		if (TryReadEnemyHealth(Enemy, Health) && Health <= 0.0f)
		{
			if (RunState)
			{
				RunState->RegisterMonsterKill();
			}
			SpawnXPAtLocation(Enemy->GetActorLocation(), 35);
			Enemy->Destroy();
			ActiveEnemies.RemoveAtSwap(Index);
		}
	}
}

void UURAborosEnemyDirectorSubsystem::CleanupActiveEnemies()
{
	ActiveEnemies.RemoveAll([](const TWeakObjectPtr<AActor>& EnemyPtr)
	{
		return !EnemyPtr.IsValid();
	});
}

void UURAborosEnemyDirectorSubsystem::SpawnWaveEnemy()
{
	UWorld* World = GetWorld();
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!World || !PlayerPawn)
	{
		return;
	}

	const bool bSpawnSkeleton = SkeletonEnemyClass && CurrentWave >= 2 && (SpawnedInWave % 3 == 2);
	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	const float Angle = FMath::FRandRange(0.0f, 2.0f * PI);
	const float Radius = SpawnRadius + FMath::FRandRange(-220.0f, 220.0f);
	const float Height = bSpawnSkeleton ? 75.0f : SpawnHeight + FMath::FRandRange(-40.0f, 120.0f);
	const FVector Offset(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Height);
	const FVector SpawnLocation = PlayerLocation + Offset;
	const FRotator SpawnRotation = (PlayerLocation - SpawnLocation).Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AActor* SpawnedEnemy = bSpawnSkeleton
		? World->SpawnActor<AActor>(SkeletonEnemyClass, SpawnLocation, SpawnRotation, SpawnParams)
		: World->SpawnActor<AURAborosGeoEnemy>(AURAborosGeoEnemy::StaticClass(), SpawnLocation, SpawnRotation, SpawnParams);

	ConfigureSpawnedEnemy(SpawnedEnemy, bSpawnSkeleton);
	if (SpawnedEnemy)
	{
		ActiveEnemies.Add(SpawnedEnemy);
		SpawnedInWave++;
	}
}

void UURAborosEnemyDirectorSubsystem::ConfigureSpawnedEnemy(AActor* EnemyActor, bool bSkeleton)
{
	if (!EnemyActor)
	{
		return;
	}

	EnemyActor->Tags.AddUnique(TEXT("URAborosEnemy"));

	if (AURAborosGeoEnemy* GeoEnemy = Cast<AURAborosGeoEnemy>(EnemyActor))
	{
		GeoEnemy->MaxHealth = 5.0f;
		GeoEnemy->CurrentHealth = 5.0f;
		return;
	}

	if (bSkeleton)
	{
		EnemyActor->Tags.AddUnique(TEXT("URAborosSkeletonEnemy"));
		for (const FName PropertyName : { TEXT("MaxHealth"), TEXT("CurrentHealth"), TEXT("Health"), TEXT("HP") })
		{
			if (FProperty* Property = EnemyActor->GetClass()->FindPropertyByName(PropertyName))
			{
				if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
				{
					FloatProperty->SetPropertyValue_InContainer(EnemyActor, 7.0f);
				}
				else if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
				{
					DoubleProperty->SetPropertyValue_InContainer(EnemyActor, 7.0);
				}
				else if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
				{
					IntProperty->SetPropertyValue_InContainer(EnemyActor, 7);
				}
			}
		}

		if (APawn* SkeletonPawn = Cast<APawn>(EnemyActor))
		{
			SkeletonPawn->SpawnDefaultController();
		}
	}
}

void UURAborosEnemyDirectorSubsystem::KillActiveEnemies()
{
	for (const TWeakObjectPtr<AActor>& EnemyPtr : ActiveEnemies)
	{
		if (AActor* Enemy = EnemyPtr.Get())
		{
			Enemy->Destroy();
		}
	}
	ActiveEnemies.Reset();
}

bool UURAborosEnemyDirectorSubsystem::TryReadEnemyHealth(AActor* EnemyActor, float& OutHealth) const
{
	if (!EnemyActor)
	{
		return false;
	}

	for (const FName PropertyName : { TEXT("CurrentHealth"), TEXT("Health"), TEXT("HP") })
	{
		if (FProperty* Property = EnemyActor->GetClass()->FindPropertyByName(PropertyName))
		{
			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				OutHealth = FloatProperty->GetPropertyValue_InContainer(EnemyActor);
				return true;
			}
			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				OutHealth = static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(EnemyActor));
				return true;
			}
			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				OutHealth = static_cast<float>(IntProperty->GetPropertyValue_InContainer(EnemyActor));
				return true;
			}
		}
	}

	return false;
}

void UURAborosEnemyDirectorSubsystem::SpawnXPAtLocation(const FVector& Location, int32 XPAmount)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const int32 OrbCount = FMath::Clamp(XPAmount / 10, 2, 6);
	for (int32 Index = 0; Index < OrbCount; ++Index)
	{
		const FVector Offset(FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(20.0f, 110.0f));
		if (AURAborosXPOrb* Orb = World->SpawnActor<AURAborosXPOrb>(AURAborosXPOrb::StaticClass(), Location + Offset, FRotator::ZeroRotator))
		{
			Orb->XPAmount = FMath::Max(1, XPAmount / OrbCount);
		}
	}
}

void UURAborosEnemyDirectorSubsystem::HandlePlayerLevelUp(int32 NewLevel)
{
	KillActiveEnemies();
	SpawnedInWave = TargetCountForWave;

	if (CurrentWave < MaxWaves)
	{
		bWaitingForUpgradeChoice = true;
		UpgradeChoiceTimeRemaining = UpgradeChoiceSeconds;
	}
}
