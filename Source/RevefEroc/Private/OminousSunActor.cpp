#include "OminousSunActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AOminousSunActor::AOminousSunActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
	
	
	SunMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SunMesh"));
	SunMesh->SetupAttachment(SceneRoot);
	SunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SunMesh->SetCastShadow(true);
	//Sun is supposed to be big
	SunMesh->SetRelativeScale3D(FVector(100.0f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SunMeshAsset(TEXT("/Game/Meshes/SM_Sun.SM_Sun"));
	if (SunMeshAsset.Succeeded())
	{
		SunMesh->SetStaticMesh(SunMeshAsset.Object);
	}
*/
	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetupAttachment(SceneRoot);
	SunLight->SetIntensity(8.0f);
	SunLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.52f));
	SunLight->bAtmosphereSunLight = true;
}

void AOminousSunActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Slow ominous axial spin on the mesh itself
	SunMesh->AddLocalRotation(SpinRate * DeltaSeconds);

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}

	const FVector CurrentLoc = GetActorLocation();
	const FVector PlayerLoc = PlayerPawn->GetActorLocation();
	const FVector TargetLoc = FVector(PlayerLoc.X, PlayerLoc.Y, PlayerLoc.Z + DesiredHeightAbovePlayer);
	const FVector ToTarget = TargetLoc - CurrentLoc;
	const float DistToPlayer = FVector::Dist(CurrentLoc, PlayerLoc);

	// Relentlessly close in using a smooth distance-based speed curve
	if (DistToPlayer > MinDistanceToPlayer)
	{
		const float DistAlpha = FMath::Clamp(
			(DistToPlayer - MinDistanceToPlayer) / FMath::Max(1.0f, FarDistance - MinDistanceToPlayer),
			0.0f,
			1.0f
		);
		const float Speed = FMath::Lerp(BaseChaseSpeed, MaxChaseSpeed, FMath::SmoothStep(0.0f, 1.0f, DistAlpha));
		const FVector Step = ToTarget.GetSafeNormal() * Speed * DeltaSeconds;
		SetActorLocation(CurrentLoc + Step);
	}

	// Keep the paired directional light aiming straight down at the player
	const FVector LightDir = (PlayerLoc - GetActorLocation()).GetSafeNormal();
	if (!LightDir.IsNearlyZero())
	{
		SunLight->SetWorldRotation(LightDir.Rotation());
	}
}
