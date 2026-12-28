#include "TitleGameMode.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "TitleScreenWidget.h"

ATitleGameMode::ATitleGameMode()
{
	DefaultPawnClass = nullptr;
	TitleWidgetClass = UTitleScreenWidget::StaticClass();
}

void ATitleGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !TitleWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RevefEroc] TitleGameMode missing PlayerController or TitleWidgetClass."));
		return;
	}

	ActiveTitleWidget = CreateWidget<UTitleScreenWidget>(PC, TitleWidgetClass);
	if (ActiveTitleWidget)
	{
		ActiveTitleWidget->AddToViewport(0);

		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(ActiveTitleWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}
}
