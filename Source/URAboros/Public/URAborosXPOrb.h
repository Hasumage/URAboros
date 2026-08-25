#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "URAborosXPOrb.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class URABOROS_API AURAborosXPOrb : public AActor
{
	GENERATED_BODY()

public:
	AURAborosXPOrb();
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	int32 XPAmount = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	float AttractRadius = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	float CollectRadius = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	float AttractSpeed = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	float BurstDuration = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	float GroundOffset = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	float Gravity = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|XP")
	float LandingTraceDistance = 120.0f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|XP")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|XP")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|XP")
	TObjectPtr<UPointLightComponent> Light;

private:
	FVector BurstVelocity = FVector::ZeroVector;
	float BurstTimeRemaining = 0.0f;
	bool bHasLanded = false;

	void TryGrantXP(AActor* PlayerActor);
	AActor* FindPlayerActor() const;
	void UpdateFalling(float DeltaTime);
};
