#include "URAborosEnemyProjectile.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "URAborosRunStateComponent.h"
#include "UObject/ConstructorHelpers.h"

AURAborosEnemyProjectile::AURAborosEnemyProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = LifeSeconds;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	RootComponent = Collision;
	Collision->InitSphereRadius(28.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.18f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Collision);
	Light->SetLightColor(FLinearColor(0.75f, 0.2f, 1.0f));
	Light->SetIntensity(1600.0f);
	Light->SetAttenuationRadius(420.0f);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 420.0f;
	Movement->MaxSpeed = 520.0f;
	Movement->ProjectileGravityScale = 0.0f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bIsHomingProjectile = true;
	Movement->HomingAccelerationMagnitude = 520.0f;
}

void AURAborosEnemyProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(LifeSeconds);
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AURAborosEnemyProjectile::HandleOverlap);
	if (UMaterialInstanceDynamic* ProjectileMaterial = Mesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		const FLinearColor ProjectileColor(0.85f, 0.15f, 1.0f, 1.0f);
		ProjectileMaterial->SetVectorParameterValue(TEXT("Color"), ProjectileColor);
		ProjectileMaterial->SetVectorParameterValue(TEXT("BaseColor"), ProjectileColor);
		ProjectileMaterial->SetVectorParameterValue(TEXT("EmissiveColor"), ProjectileColor * 2.5f);
	}
}

void AURAborosEnemyProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float Pulse = 0.75f + FMath::Sin(GetWorld()->GetTimeSeconds() * 7.0f) * 0.25f;
	Mesh->SetWorldScale3D(FVector(0.16f + Pulse * 0.07f));
	Light->SetIntensity(1200.0f + Pulse * 900.0f);
}

void AURAborosEnemyProjectile::LaunchAt(AActor* NewTarget, const FVector& Direction)
{
	TargetActor = NewTarget;
	Movement->Velocity = Direction.GetSafeNormal() * Movement->InitialSpeed;
	if (TargetActor && TargetActor->GetRootComponent())
	{
		Movement->HomingTargetComponent = TargetActor->GetRootComponent();
	}
}

void AURAborosEnemyProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this || OtherActor == GetOwner())
	{
		return;
	}

	if (OtherActor == TargetActor || OtherActor == UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UURAborosRunStateComponent* RunState = OtherActor->FindComponentByClass<UURAborosRunStateComponent>())
		{
			RunState->ApplyDamage(Damage);
		}
		else
		{
			UGameplayStatics::ApplyDamage(OtherActor, Damage, GetInstigatorController(), this, nullptr);
		}
		Destroy();
	}
}
