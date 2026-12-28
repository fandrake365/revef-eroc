#include "GameplayGameMode.h"

#include "GameFramework/PlayerController.h"
#include "SpherePlayerPawn.h"

AGameplayGameMode::AGameplayGameMode()
{
	DefaultPawnClass = ASpherePlayerPawn::StaticClass();
}

void AGameplayGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}
