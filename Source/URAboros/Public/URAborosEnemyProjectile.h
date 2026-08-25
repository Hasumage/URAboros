#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "URAborosEnemyProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class URABOROS_API AURAborosEnemyProjectile : public AActor
{
	GENERATED_BODY()

public:
	AURAborosEnemyProjectile();
	virtual void Tick(float DeltaTime) override;

	void LaunchAt(AActor* NewTarget, const FVector& Direction);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Projectile")
	float Damage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Projectile")
	float LifeSeconds = 7.0f;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Projectile")
	TObjectPtr<UPointLightComponent> Light;

private:
	UPROPERTY()
	TObjectPtr<AActor> TargetActor;
};
