#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StaminaHudWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS()
class REVEFEROC_API UStaminaHudWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UTextBlock> StaminaText;

	UPROPERTY()
	TObjectPtr<UProgressBar> StaminaBar;
};
