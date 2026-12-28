#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TitleScreenWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS()
class REVEFEROC_API UTitleScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TitleScreen")
	FName GameplayMapName = TEXT("L_Gameplay");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TitleScreen")
	FString DefaultSaveSlot = TEXT("RevefErocSlot1");

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void BuildDefaultWidgetTree();
	UButton* CreateMenuButton(class UVerticalBox* ParentBox, const FString& Name, const FString& Label);

	UFUNCTION()
	void HandleNewGameClicked();

	UFUNCTION()
	void HandleOptionsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UPROPERTY()
	TObjectPtr<UButton> BtnNewGame;

	UPROPERTY()
	TObjectPtr<UButton> BtnOptions;

	UPROPERTY()
	TObjectPtr<UButton> BtnQuit;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;
};
