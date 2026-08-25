#include "URAborosXPOrb.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "URAborosRunStateComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

AURAborosXPOrb::AURAborosXPOrb()
{
	PrimaryActorTick.bCanEverTick = true;
	SetLifeSpan(18.0f);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	RootComponent = Collision;
	Collision->InitSphereRadius(34.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.22f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Collision);
	Light->SetLightColor(FLinearColor(0.0f, 0.9f, 1.0f));
	Light->SetIntensity(900.0f);
	Light->SetAttenuationRadius(260.0f);
}

void AURAborosXPOrb::BeginPlay()
{
	Super::BeginPlay();

	const FVector Horizontal(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f);
	BurstVelocity = Horizontal.GetSafeNormal() * FMath::FRandRange(220.0f, 380.0f) + FVector(0.0f, 0.0f, FMath::FRandRange(180.0f, 320.0f));
	BurstTimeRemaining = BurstDuration;
	bHasLanded = false;

	if (UMaterialInstanceDynamic* XPMaterial = Mesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		const FLinearColor XPColor(0.0f, 1.0f, 0.65f, 1.0f);
		XPMaterial->SetVectorParameterValue(TEXT("Color"), XPColor);
		XPMaterial->SetVectorParameterValue(TEXT("BaseColor"), XPColor);
		XPMaterial->SetVectorParameterValue(TEXT("EmissiveColor"), XPColor * 2.2f);
	}
}

void AURAborosXPOrb::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AddActorWorldRotation(FRotator(0.0f, 180.0f * DeltaTime, 80.0f * DeltaTime));
	if (!bHasLanded)
	{
		UpdateFalling(DeltaTime);
		return;
	}

	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, FMath::Sin(GetWorld()->GetTimeSeconds() * 5.0f) * 4.0f));

	AActor* PlayerActor = FindPlayerActor();
	if (!PlayerActor)
	{
		return;
	}

	const float Distance = FVector::Dist(PlayerActor->GetActorLocation(), GetActorLocation());
	if (Distance <= CollectRadius)
	{
		TryGrantXP(PlayerActor);
		Destroy();
		return;
	}

	if (Distance <= AttractRadius)
	{
		const FVector Direction = (PlayerActor->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f) - GetActorLocation()).GetSafeNormal();
		SetActorLocation(GetActorLocation() + Direction * AttractSpeed * DeltaTime, true);
	}
}

void AURAborosXPOrb::UpdateFalling(float DeltaTime)
{
	BurstTimeRemaining = FMath::Max(0.0f, BurstTimeRemaining - DeltaTime);
	BurstVelocity.Z -= Gravity * DeltaTime;

	const FVector CurrentLocation = GetActorLocation();
	FVector NextLocation = CurrentLocation + BurstVelocity * DeltaTime;

	FHitResult GroundHit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(URAborosXPOrbGroundTrace), false, this);
	const FVector TraceStart = NextLocation + FVector(0.0f, 0.0f, GroundOffset);
	const FVector TraceEnd = NextLocation - FVector(0.0f, 0.0f, LandingTraceDistance);
	const bool bHitGround = GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_WorldStatic, QueryParams);

	if (bHitGround && BurstVelocity.Z <= 0.0f)
	{
		NextLocation.Z = GroundHit.ImpactPoint.Z + GroundOffset;
		BurstVelocity = FVector::ZeroVector;
		bHasLanded = true;
		Mesh->SetRelativeLocation(FVector::ZeroVector);
		SetActorLocation(NextLocation, false);
		return;
	}

	SetActorLocation(NextLocation, true);
	BurstVelocity.X *= FMath::Clamp(1.0f - 3.5f * DeltaTime, 0.0f, 1.0f);
	BurstVelocity.Y *= FMath::Clamp(1.0f - 3.5f * DeltaTime, 0.0f, 1.0f);
}

AActor* AURAborosXPOrb::FindPlayerActor() const
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	return PlayerPawn;
}

void AURAborosXPOrb::TryGrantXP(AActor* PlayerActor)
{
	if (!PlayerActor)
	{
		return;
	}

	bool bGranted = false;
	if (UURAborosRunStateComponent* RunState = PlayerActor->FindComponentByClass<UURAborosRunStateComponent>())
	{
		RunState->AddExperience(XPAmount);
		bGranted = true;
	}

	TArray<UActorComponent*> Components;
	PlayerActor->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (!Component || !Component->GetClass()->GetName().Contains(TEXT("PlayerProgress")))
		{
			continue;
		}

		if (UFunction* AddXPFunction = Component->FindFunction(TEXT("AddXP")))
		{
			struct FAddXPParams
			{
				int32 XPAmount;
			};

			FAddXPParams Params{ XPAmount };
			Component->ProcessEvent(AddXPFunction, &Params);
			bGranted = true;
			break;
		}
	}

	if (!bGranted)
	{
		UE_LOG(LogTemp, Warning, TEXT("URAborosXPOrb could not find a player XP component on %s."), *GetNameSafe(PlayerActor));
	}
}
