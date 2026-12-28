#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TitleGameMode.generated.h"

class UTitleScreenWidget;

UCLASS()
class REVEFEROC_API ATitleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATitleGameMode();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TitleScreen")
	TSubclassOf<UTitleScreenWidget> TitleWidgetClass;

private:
	UPROPERTY()
	TObjectPtr<UTitleScreenWidget> ActiveTitleWidget;
};
