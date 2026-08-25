#include "URAborosGeoEnemy.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "URAborosEnemyProjectile.h"
#include "URAborosRunStateComponent.h"
#include "URAborosXPOrb.h"
#include "UObject/ConstructorHelpers.h"

AURAborosGeoEnemy::AURAborosGeoEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	RootComponent = Collision;
	Collision->InitSphereRadius(72.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Collision->SetCollisionObjectType(ECC_Pawn);
	Collision->SetCollisionResponseToAllChannels(ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Collision->SetGenerateOverlapEvents(true);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.95f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("CoreLight"));
	Light->SetupAttachment(Collision);
	Light->SetLightColor(FLinearColor(0.1f, 0.75f, 1.0f));
	Light->SetIntensity(1800.0f);
	Light->SetAttenuationRadius(520.0f);

	CrackA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrackA"));
	CrackA->SetupAttachment(Mesh);
	CrackA->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrackA->SetRelativeLocation(FVector(0.0f, -52.0f, 28.0f));
	CrackA->SetRelativeRotation(FRotator(0.0f, 0.0f, 24.0f));
	CrackA->SetRelativeScale3D(FVector(0.06f, 0.012f, 0.42f));
	CrackA->SetVisibility(false);

	CrackB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrackB"));
	CrackB->SetupAttachment(Mesh);
	CrackB->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrackB->SetRelativeLocation(FVector(42.0f, 0.0f, -14.0f));
	CrackB->SetRelativeRotation(FRotator(0.0f, 64.0f, -18.0f));
	CrackB->SetRelativeScale3D(FVector(0.05f, 0.012f, 0.36f));
	CrackB->SetVisibility(false);

	CrackC = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrackC"));
	CrackC->SetupAttachment(Mesh);
	CrackC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrackC->SetRelativeLocation(FVector(-34.0f, 44.0f, 8.0f));
	CrackC->SetRelativeRotation(FRotator(0.0f, -38.0f, 39.0f));
	CrackC->SetRelativeScale3D(FVector(0.045f, 0.012f, 0.3f));
	CrackC->SetVisibility(false);

	ProjectileClass = AURAborosEnemyProjectile::StaticClass();
	XPOrbClass = AURAborosXPOrb::StaticClass();
}

void AURAborosGeoEnemy::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
	SpawnLocation = GetActorLocation();
	FireTimer = FMath::FRandRange(0.8f, FireCooldown);
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AURAborosGeoEnemy::HandleOverlap);
	Collision->OnComponentHit.AddDynamic(this, &AURAborosGeoEnemy::HandleHit);
	DamageMaterial = Mesh->CreateAndSetMaterialInstanceDynamic(0);
	if (CrackA)
	{
		CrackA->SetStaticMesh(Mesh->GetStaticMesh());
	}
	if (CrackB)
	{
		CrackB->SetStaticMesh(Mesh->GetStaticMesh());
	}
	if (CrackC)
	{
		CrackC->SetStaticMesh(Mesh->GetStaticMesh());
	}
	UpdateDamageVisuals();
}

void AURAborosGeoEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bDead)
	{
		return;
	}

	Mesh->AddLocalRotation(FRotator(50.0f * DeltaTime, 85.0f * DeltaTime, 35.0f * DeltaTime));
	const float Pulse = 0.82f + FMath::Sin(GetWorld()->GetTimeSeconds() * 4.0f + GetUniqueID()) * 0.12f;
	Mesh->SetRelativeScale3D(FVector(Pulse));
	Light->SetIntensity(1500.0f + Pulse * 700.0f + (1.0f - FMath::Clamp(CurrentHealth / FMath::Max(1.0f, MaxHealth), 0.0f, 1.0f)) * 900.0f);

	AActor* PlayerActor = FindPlayerActor();
	if (!PlayerActor || !CanSeePlayer(PlayerActor))
	{
		const FVector IdleLocation = SpawnLocation + FVector(0.0f, 0.0f, FMath::Sin(GetWorld()->GetTimeSeconds() * 1.7f + GetUniqueID()) * 55.0f);
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), IdleLocation, DeltaTime, 1.6f), true);
		return;
	}

	MoveAroundPlayer(PlayerActor, DeltaTime);
	TryShoot(PlayerActor, DeltaTime);
}

float AURAborosGeoEnemy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	CurrentHealth = FMath::Max(0.0f, CurrentHealth - DamageAmount);
	UpdateDamageVisuals();
	Light->SetLightColor(FLinearColor(1.0f, 0.25f, 0.1f));
	GetWorldTimerManager().SetTimerForNextTick([this]()
	{
		if (!bDead && Light)
		{
			Light->SetLightColor(FLinearColor(0.1f, 0.75f, 1.0f));
		}
	});

	if (CurrentHealth <= 0.0f)
	{
		Die();
	}

	return DamageAmount;
}


void AURAborosGeoEnemy::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryApplyProjectileDamage(OtherActor);
}

void AURAborosGeoEnemy::HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	TryApplyProjectileDamage(OtherActor);
}

bool AURAborosGeoEnemy::TryApplyProjectileDamage(AActor* OtherActor)
{
	if (bDead || !OtherActor || OtherActor == this || OtherActor->IsA(AURAborosEnemyProjectile::StaticClass()))
	{
		return false;
	}

	const FString ActorName = OtherActor->GetName();
	const FString ClassName = OtherActor->GetClass()->GetName();
	FProperty* DamageProperty = OtherActor->GetClass()->FindPropertyByName(TEXT("BaseDamage"));
	if (!DamageProperty)
	{
		DamageProperty = OtherActor->GetClass()->FindPropertyByName(TEXT("Damage"));
	}

	const bool bLooksLikePlayerProjectile = ActorName.Contains(TEXT("Bullet")) || ClassName.Contains(TEXT("Bullet")) || ActorName.Contains(TEXT("Projectile")) || ClassName.Contains(TEXT("Projectile"));
	if (!bLooksLikePlayerProjectile && !DamageProperty)
	{
		return false;
	}

	float BulletDamage = 10.0f;
	if (DamageProperty)
	{
		if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(DamageProperty))
		{
			BulletDamage = static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(OtherActor));
		}
		else if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(DamageProperty))
		{
			BulletDamage = FloatProperty->GetPropertyValue_InContainer(OtherActor);
		}
		else if (FIntProperty* IntProperty = CastField<FIntProperty>(DamageProperty))
		{
			BulletDamage = static_cast<float>(IntProperty->GetPropertyValue_InContainer(OtherActor));
		}
	}

	TakeDamage(BulletDamage, FDamageEvent(), nullptr, OtherActor);
	OtherActor->Destroy();
	return true;
}
AActor* AURAborosGeoEnemy::FindPlayerActor() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

bool AURAborosGeoEnemy::CanSeePlayer(AActor* PlayerActor) const
{
	if (!PlayerActor)
	{
		return false;
	}

	const FVector Start = GetActorLocation();
	const FVector End = PlayerActor->GetActorLocation() + FVector(0.0f, 0.0f, 65.0f);
	if (FVector::DistSquared(Start, End) > FMath::Square(SightRadius))
	{
		return false;
	}

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(URAborosGeoEnemySight), false, this);
	GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	return !Hit.bBlockingHit || Hit.GetActor() == PlayerActor;
}

void AURAborosGeoEnemy::MoveAroundPlayer(AActor* PlayerActor, float DeltaTime)
{
	const FVector PlayerLocation = PlayerActor->GetActorLocation();
	FVector FromPlayer = GetActorLocation() - PlayerLocation;
	FromPlayer.Z = 0.0f;
	if (FromPlayer.IsNearlyZero())
	{
		FromPlayer = FVector::ForwardVector;
	}

	const FVector Away = FromPlayer.GetSafeNormal();
	const FVector Tangent = FVector::CrossProduct(FVector::UpVector, Away).GetSafeNormal();
	const float OrbitSide = (GetUniqueID() % 2 == 0) ? 1.0f : -1.0f;
	const FVector Desired = PlayerLocation + Away * PreferredDistance + Tangent * OrbitSide * 180.0f + FVector(0.0f, 0.0f, HoverHeight);
	const FVector NewLocation = FMath::VInterpTo(GetActorLocation(), Desired, DeltaTime, MoveSpeed / 260.0f);
	SetActorLocation(NewLocation, true);

	const FRotator LookAtRotation = (PlayerLocation - GetActorLocation()).Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), LookAtRotation, DeltaTime, 4.0f));
}

void AURAborosGeoEnemy::TryShoot(AActor* PlayerActor, float DeltaTime)
{
	FireTimer -= DeltaTime;
	if (FireTimer > 0.0f || !ProjectileClass)
	{
		return;
	}

	FireTimer = FireCooldown + FMath::FRandRange(-0.45f, 0.75f);
	const FVector MuzzleLocation = GetActorLocation() + (PlayerActor->GetActorLocation() - GetActorLocation()).GetSafeNormal() * 95.0f;
	const FVector AimPoint = PlayerActor->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	const FVector Direction = (AimPoint - MuzzleLocation).GetSafeNormal();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = GetInstigator();
	AURAborosEnemyProjectile* Projectile = GetWorld()->SpawnActor<AURAborosEnemyProjectile>(ProjectileClass, MuzzleLocation, Direction.Rotation(), SpawnParams);
	if (Projectile)
	{
		Projectile->LaunchAt(PlayerActor, Direction);
	}
}

void AURAborosGeoEnemy::Die()
{
	if (bDead)
	{
		return;
	}

	bDead = true;
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UURAborosRunStateComponent* RunState = PlayerPawn->FindComponentByClass<UURAborosRunStateComponent>())
		{
			RunState->RegisterMonsterKill();
		}
	}

	if (XPOrbClass)
	{
		const int32 OrbCount = FMath::Clamp(XPDropAmount / 10, 2, 6);
		for (int32 Index = 0; Index < OrbCount; ++Index)
		{
			const FVector Offset = FVector(FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(10.0f, 80.0f));
			AURAborosXPOrb* Orb = GetWorld()->SpawnActor<AURAborosXPOrb>(XPOrbClass, GetActorLocation() + Offset, FRotator::ZeroRotator);
			if (Orb)
			{
				Orb->XPAmount = FMath::Max(1, XPDropAmount / OrbCount);
			}
		}
	}

	SpawnBreakFragments();
	Destroy();
}

void AURAborosGeoEnemy::UpdateDamageVisuals()
{
	const float HealthAlpha = FMath::Clamp(CurrentHealth / FMath::Max(1.0f, MaxHealth), 0.0f, 1.0f);
	const float DamageAlpha = 1.0f - HealthAlpha;
	const FLinearColor HealthyColor(0.05f, 0.95f, 1.0f, 1.0f);
	const FLinearColor HurtColor(1.0f, 0.55f, 0.05f, 1.0f);
	const FLinearColor CriticalColor(1.0f, 0.05f, 0.02f, 1.0f);
	const FLinearColor EnemyColor = DamageAlpha < 0.55f
		? FLinearColor::LerpUsingHSV(HealthyColor, HurtColor, DamageAlpha / 0.55f)
		: FLinearColor::LerpUsingHSV(HurtColor, CriticalColor, (DamageAlpha - 0.55f) / 0.45f);

	if (DamageMaterial)
	{
		DamageMaterial->SetVectorParameterValue(TEXT("Color"), EnemyColor);
		DamageMaterial->SetVectorParameterValue(TEXT("BaseColor"), EnemyColor);
		DamageMaterial->SetVectorParameterValue(TEXT("EmissiveColor"), EnemyColor * (0.45f + DamageAlpha));
	}

	if (Light)
	{
		Light->SetLightColor(EnemyColor);
	}
	if (CrackA)
	{
		CrackA->SetVisibility(DamageAlpha >= 0.25f);
	}
	if (CrackB)
	{
		CrackB->SetVisibility(DamageAlpha >= 0.50f);
	}
	if (CrackC)
	{
		CrackC->SetVisibility(DamageAlpha >= 0.75f);
	}
}

void AURAborosGeoEnemy::SpawnBreakFragments()
{
	UWorld* World = GetWorld();
	if (!World || !Mesh || !Mesh->GetStaticMesh())
	{
		return;
	}

	for (int32 Index = 0; Index < 7; ++Index)
	{
		const FVector Offset(FMath::FRandRange(-55.0f, 55.0f), FMath::FRandRange(-55.0f, 55.0f), FMath::FRandRange(-25.0f, 55.0f));
		UStaticMeshComponent* Fragment = NewObject<UStaticMeshComponent>(this);
		Fragment->RegisterComponentWithWorld(World);
		Fragment->SetStaticMesh(Mesh->GetStaticMesh());
		Fragment->SetWorldLocation(GetActorLocation() + Offset);
		Fragment->SetWorldRotation(FRotator(FMath::FRandRange(-70.0f, 70.0f), FMath::FRandRange(-180.0f, 180.0f), FMath::FRandRange(-70.0f, 70.0f)));
		Fragment->SetWorldScale3D(FVector(FMath::FRandRange(0.08f, 0.18f)));
		Fragment->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
		Fragment->SetSimulatePhysics(true);
		if (DamageMaterial)
		{
			Fragment->SetMaterial(0, DamageMaterial);
		}
		Fragment->AddImpulse(FVector(FMath::FRandRange(-260.0f, 260.0f), FMath::FRandRange(-260.0f, 260.0f), FMath::FRandRange(160.0f, 420.0f)), NAME_None, true);
	}
}
