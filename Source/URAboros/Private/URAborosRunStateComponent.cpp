#include "URAborosRunStateComponent.h"

#include "Engine/GameInstance.h"
#include "URAborosApiClientSubsystem.h"
#include "UObject/UnrealType.h"

UURAborosRunStateComponent::UURAborosRunStateComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UURAborosRunStateComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		RespawnLocation = Owner->GetActorLocation();
	}
}

void UURAborosRunStateComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bInvulnerable)
	{
		return;
	}

	InvulnerabilityTimeRemaining = FMath::Max(0.0f, InvulnerabilityTimeRemaining - DeltaTime);
	if (InvulnerabilityTimeRemaining <= 0.0f)
	{
		bInvulnerable = false;
		BroadcastChanged();
	}
}

void UURAborosRunStateComponent::ResetRunState()
{
	CurrentLevel = 1;
	CurrentXP = 0;
	CurrentHealth = MaxHealth;
	CurrentLives = MaxLives;
	CurrentMonsterKills = 0;
	bGameOver = false;
	bInvulnerable = false;
	bKillScoreSubmitted = false;
	InvulnerabilityTimeRemaining = 0.0f;
	if (AActor* Owner = GetOwner())
	{
		RespawnLocation = Owner->GetActorLocation();
	}
	BroadcastChanged();
}

void UURAborosRunStateComponent::AddExperience(int32 XPAmount)
{
	if (bGameOver || XPAmount <= 0 || XPPerLevel <= 0)
	{
		return;
	}

	if (IsMaxLevel())
	{
		CurrentXP = XPPerLevel;
		BroadcastChanged();
		return;
	}

	CurrentXP += XPAmount;
	bool bLeveledUp = false;
	while (CurrentXP >= XPPerLevel && CurrentLevel < MaxLevel)
	{
		CurrentXP -= XPPerLevel;
		CurrentLevel++;
		bLeveledUp = true;
	}

	if (IsMaxLevel())
	{
		CurrentXP = XPPerLevel;
	}

	BroadcastChanged();
	if (bLeveledUp)
	{
		OnLevelUp.Broadcast(CurrentLevel);
	}
}

void UURAborosRunStateComponent::ApplyDamage(float DamageAmount)
{
	if (bGameOver || bInvulnerable || DamageAmount <= 0.0f)
	{
		return;
	}

	CurrentHealth -= DamageAmount;
	if (CurrentHealth > 0.0f)
	{
		BroadcastChanged();
		return;
	}

	CurrentLives--;
	if (CurrentLives <= 0)
	{
		CurrentLives = 0;
		CurrentHealth = 0.0f;
		bGameOver = true;
		BroadcastChanged();
		SubmitKillScoreToServer();
		OnGameOver.Broadcast();
		return;
	}

	CurrentHealth = MaxHealth;
	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorLocation(RespawnLocation, false, nullptr, ETeleportType::TeleportPhysics);
	}
	StartRespawnInvulnerability();
	BroadcastChanged();
}

void UURAborosRunStateComponent::Heal(float HealAmount)
{
	if (bGameOver || HealAmount <= 0.0f)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth + HealAmount, 0.0f, MaxHealth);
	BroadcastChanged();
}

void UURAborosRunStateComponent::RegisterMonsterKill(int32 KillCount)
{
	if (bGameOver || KillCount <= 0)
	{
		return;
	}

	CurrentMonsterKills += KillCount;
	BroadcastChanged();
}

float UURAborosRunStateComponent::GetXPPercent() const
{
	if (XPPerLevel <= 0)
	{
		return 0.0f;
	}

	return FMath::Clamp(static_cast<float>(CurrentXP) / static_cast<float>(XPPerLevel), 0.0f, 1.0f);
}

float UURAborosRunStateComponent::GetHealthPercent() const
{
	if (MaxHealth <= 0.0f)
	{
		return 0.0f;
	}

	return FMath::Clamp(CurrentHealth / MaxHealth, 0.0f, 1.0f);
}

bool UURAborosRunStateComponent::IsMaxLevel() const
{
	return CurrentLevel >= MaxLevel;
}

float UURAborosRunStateComponent::GetInvulnerabilityPercent() const
{
	if (RespawnInvulnerabilitySeconds <= 0.0f)
	{
		return 0.0f;
	}

	return FMath::Clamp(InvulnerabilityTimeRemaining / RespawnInvulnerabilitySeconds, 0.0f, 1.0f);
}

void UURAborosRunStateComponent::BroadcastChanged()
{
	OnRunStateChanged.Broadcast();
}

void UURAborosRunStateComponent::StartRespawnInvulnerability()
{
	bInvulnerable = RespawnInvulnerabilitySeconds > 0.0f;
	InvulnerabilityTimeRemaining = bInvulnerable ? RespawnInvulnerabilitySeconds : 0.0f;
}

void UURAborosRunStateComponent::SubmitKillScoreToServer()
{
	if (bKillScoreSubmitted || CurrentMonsterKills <= 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	if (!GameInstance)
	{
		return;
	}

	if (UURAborosApiClientSubsystem* ApiClient = GameInstance->GetSubsystem<UURAborosApiClientSubsystem>())
	{
		bKillScoreSubmitted = true;
		ApiClient->SubmitMonsterKills(ResolvePlayerName(), CurrentMonsterKills, CurrentLevel, 0);
	}
}

FString UURAborosRunStateComponent::ResolvePlayerName() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	if (!GameInstance)
	{
		return TEXT("Player");
	}

	if (FStrProperty* PlayerNameProperty = FindFProperty<FStrProperty>(GameInstance->GetClass(), TEXT("PlayerName")))
	{
		const FString PlayerName = PlayerNameProperty->GetPropertyValue_InContainer(GameInstance).TrimStartAndEnd();
		if (!PlayerName.IsEmpty())
		{
			return PlayerName;
		}
	}

	return TEXT("Player");
}
