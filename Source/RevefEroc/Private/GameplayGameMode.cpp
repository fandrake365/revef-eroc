#include "GameplayGameMode.h"

#include "Blueprint/UserWidget.h"
#include "CelestialOrbitSystem.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "FirstPersonPlayerCharacter.h"
#include "GameFramework/PlayerController.h"
#include "OminousSunActor.h"
#include "StaminaHudWidget.h"

AGameplayGameMode::AGameplayGameMode()
{
	DefaultPawnClass = AFirstPersonPlayerCharacter::StaticClass();
}

void AGameplayGameMode::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;

		if (UStaminaHudWidget* Hud = CreateWidget<UStaminaHudWidget>(PC, UStaminaHudWidget::StaticClass()))
		{
			Hud->AddToViewport(10);
		}
	}

	// Replace static sun mesh & standalone directional light with the paired ominous chasing sun
	bool bHasOminousSun = false;
	for (TActorIterator<AOminousSunActor> It(World); It; ++It)
	{
		bHasOminousSun = true;
		break;
	}

	if (!bHasOminousSun)
	{
		FVector SpawnLoc(2600.0f, -1200.0f, 1200.0f);
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			if (It->GetActorNameOrLabel().Contains(TEXT("SunCelestialMesh")))
			{
				SpawnLoc = It->GetActorLocation();
				It->Destroy();
			}
		}
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			It->Destroy();
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		World->SpawnActor<AOminousSunActor>(AOminousSunActor::StaticClass(), SpawnLoc, FRotator::ZeroRotator, SpawnParams);
	}

	// Ensure the orbiting second Sun + Moon system with dynamic sky color is active
	bool bHasOrbitSystem = false;
	for (TActorIterator<ACelestialOrbitSystem> It(World); It; ++It)
	{
		bHasOrbitSystem = true;
		break;
	}
	if (!bHasOrbitSystem)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		World->SpawnActor<ACelestialOrbitSystem>(ACelestialOrbitSystem::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	}
}
