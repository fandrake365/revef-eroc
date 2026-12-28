#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RevefErocSaveGame.generated.h"

UCLASS()
class REVEFEROC_API URevefErocSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* DefaultSlotName = TEXT("RevefErocSlot1");
	static constexpr int32 DefaultUserIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	FString SaveSlotName = DefaultSlotName;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	int32 SaveVersion = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	FString LastMapName = TEXT("L_Gameplay");

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	FVector PlayerLocation = FVector(0.0f, 0.0f, 100.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	FString CreatedAtUtc;

	UFUNCTION(BlueprintCallable, Category = "Save")
	static URevefErocSaveGame* InitializeNewSave(
		const FString& SlotName = TEXT("RevefErocSlot1"),
		int32 UserIndex = 0,
		const FString& InitialMapName = TEXT("L_Gameplay")
	);
};
