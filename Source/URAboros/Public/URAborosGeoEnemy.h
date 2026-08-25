#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "URAborosGeoEnemy.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class AURAborosEnemyProjectile;
class AURAborosXPOrb;

UCLASS()
class URABOROS_API AURAborosGeoEnemy : public AActor
{
	GENERATED_BODY()

public:
	AURAborosGeoEnemy();
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	float MaxHealth = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	float CurrentHealth = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	float SightRadius = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	float HoverHeight = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	float MoveSpeed = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	float PreferredDistance = 850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	float FireCooldown = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="URAboros|Enemy")
	int32 XPDropAmount = 35;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Enemy")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Enemy")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Enemy")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DamageMaterial;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Enemy")
	TObjectPtr<UStaticMeshComponent> CrackA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Enemy")
	TObjectPtr<UStaticMeshComponent> CrackB;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="URAboros|Enemy")
	TObjectPtr<UStaticMeshComponent> CrackC;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="URAboros|Enemy")
	TSubclassOf<AURAborosEnemyProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="URAboros|Enemy")
	TSubclassOf<AURAborosXPOrb> XPOrbClass;

private:
	float FireTimer = 0.0f;
	FVector SpawnLocation = FVector::ZeroVector;
	bool bDead = false;

	AActor* FindPlayerActor() const;
	bool CanSeePlayer(AActor* PlayerActor) const;
	void MoveAroundPlayer(AActor* PlayerActor, float DeltaTime);
	void TryShoot(AActor* PlayerActor, float DeltaTime);
	bool TryApplyProjectileDamage(AActor* OtherActor);
	void Die();
	void UpdateDamageVisuals();
	void SpawnBreakFragments();
};
