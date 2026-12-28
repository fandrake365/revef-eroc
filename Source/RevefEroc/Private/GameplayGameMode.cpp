#include "GameplayGameMode.h"

#include "FirstPersonPlayerCharacter.h"
#include "GameFramework/PlayerController.h"

AGameplayGameMode::AGameplayGameMode()
{
	DefaultPawnClass = AFirstPersonPlayerCharacter::StaticClass();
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
