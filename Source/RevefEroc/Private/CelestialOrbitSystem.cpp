#include "CelestialOrbitSystem.h"
#include "GlobalProperties.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
//Axis rotation has been intentionaly changed
ACelestialOrbitSystem::ACelestialOrbitSystem()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	OrbitingSunMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OrbitingSunMesh"));
	OrbitingSunMesh->SetupAttachment(SceneRoot);
	OrbitingSunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OrbitingSunMesh->SetCastShadow(false);
	OrbitingSunMesh->SetRelativeScale3D(FVector(PlanetSize));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SunAsset(TEXT("/Game/Meshes/SM_Sun.SM_Sun"));
	if (SunAsset.Succeeded())
	{
		OrbitingSunMesh->SetStaticMesh(SunAsset.Object);
	}

	OrbitingMoonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OrbitingMoonMesh"));
	OrbitingMoonMesh->SetupAttachment(SceneRoot);
	OrbitingMoonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OrbitingMoonMesh->SetCastShadow(false);
	OrbitingMoonMesh->SetRelativeScale3D(FVector(PlanetSize));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MoonAsset(TEXT("/Game/Meshes/SM_Moon.SM_Moon"));
	if (MoonAsset.Succeeded())
	{
		OrbitingMoonMesh->SetStaticMesh(MoonAsset.Object);
	}

	OrbitLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("OrbitLight"));
	OrbitLight->SetupAttachment(SceneRoot);
	OrbitLight->SetIntensity(3.5f);
	OrbitLight->SetLightColor(SunSkyColor);
}

void ACelestialOrbitSystem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	OrbitAngle += OrbitSpeedRadPerSec * DeltaSeconds;

	const FVector Center = GetActorLocation();
	const FVector SunPos = Center + FVector(
		FMath::Cos(OrbitAngle) * OrbitRadius,
		OrbitHeight + FMath::Sin(OrbitAngle * 0.5f) * 250.0f,
		FMath::Sin(OrbitAngle) * OrbitRadius
		
	);
	const float MoonAngle = OrbitAngle + PI;
	const FVector MoonPos = Center + FVector(
		FMath::Cos(MoonAngle) * OrbitRadius,
		OrbitHeight + FMath::Sin(MoonAngle * 0.5f) * 250.0f,
		FMath::Sin(MoonAngle) * OrbitRadius
	);

	OrbitingSunMesh->SetWorldLocation(SunPos);
	OrbitingSunMesh->AddLocalRotation(FRotator(0.0f, 10.0f * DeltaSeconds, 0.0f));
	OrbitingMoonMesh->SetWorldLocation(MoonPos);
	OrbitingMoonMesh->AddLocalRotation(FRotator(0.0f, -6.0f * DeltaSeconds, 0.0f));

	// Determine whether player is looking more at the orbiting Sun (orange) or Moon (dark purple)
	float TargetSunBlend = CurrentSunBlend;
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PlayerPawn && PC)
	{
		FVector CamLoc;
		FRotator CamRot;
		PC->GetPlayerViewPoint(CamLoc, CamRot);
		const FVector ViewDir = CamRot.Vector().GetSafeNormal();

		const float SunDot = FVector::DotProduct(ViewDir, (SunPos - CamLoc).GetSafeNormal());
		const float MoonDot = FVector::DotProduct(ViewDir, (MoonPos - CamLoc).GetSafeNormal());

		if (SunDot > MoonDot)
		{
			TargetSunBlend = FMath::Clamp((SunDot - MoonDot) * 2.0f + 0.5f, 0.5f, 1.0f);
		}
		else
		{
			TargetSunBlend = FMath::Clamp(0.5f - (MoonDot - SunDot) * 2.0f, 0.0f, 0.5f);
		}

		// Apply subtle unmistakable skybox/screen tint on the player camera
		if (UCameraComponent* Cam = PlayerPawn->FindComponentByClass<UCameraComponent>())
		{
			const FLinearColor TintColor = FMath::Lerp(MoonSkyColor, SunSkyColor, CurrentSunBlend);
			Cam->PostProcessSettings.bOverride_SceneColorTint = true;
			Cam->PostProcessSettings.SceneColorTint = FMath::Lerp(FLinearColor::White, TintColor, 0.45f);
		}
	}

	CurrentSunBlend = FMath::FInterpTo(CurrentSunBlend, TargetSunBlend, DeltaSeconds, SkyBlendSpeed);
	const FLinearColor ActiveSkyColor = FMath::Lerp(MoonSkyColor, SunSkyColor, CurrentSunBlend);

	OrbitLight->SetLightColor(ActiveSkyColor);
	OrbitLight->SetIntensity(FMath::Lerp(1.6f, 5.0f, CurrentSunBlend));
	const FVector SourcePos = FMath::Lerp(MoonPos, SunPos, CurrentSunBlend);
	OrbitLight->SetWorldRotation((Center - SourcePos).GetSafeNormal().Rotation());

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			if (USkyLightComponent* SLC = It->GetLightComponent())
			{
				SLC->SetLightColor(ActiveSkyColor);
				SLC->SetIntensity(FMath::Lerp(0.6f, 1.8f, CurrentSunBlend));
			}
		}
		for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
		{
			if (UExponentialHeightFogComponent* Fog = It->GetComponent())
			{
				Fog->SetFogInscatteringColor(ActiveSkyColor);
			}
		}
	}
}
