#include "RevefErocSaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"

URevefErocSaveGame* URevefErocSaveGame::InitializeNewSave(
	const FString& SlotName,
	int32 UserIndex,
	const FString& InitialMapName
)
{
	URevefErocSaveGame* SaveObj = Cast<URevefErocSaveGame>(
		UGameplayStatics::CreateSaveGameObject(URevefErocSaveGame::StaticClass())
	);
	if (!SaveObj)
	{
		UE_LOG(LogTemp, Error, TEXT("[RevefEroc] Failed to create save game object."));
		return nullptr;
	}

	SaveObj->SaveSlotName = SlotName;
	SaveObj->SaveVersion = 1;
	SaveObj->LastMapName = InitialMapName;
	SaveObj->PlayerLocation = FVector(0.0f, 0.0f, 100.0f);
	SaveObj->CreatedAtUtc = FDateTime::UtcNow().ToIso8601();

	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveObj, SlotName, UserIndex);
	UE_LOG(
		LogTemp,
		Log,
		TEXT("[RevefEroc] InitializeNewSave slot='%s' map='%s' saved=%s"),
		*SlotName,
		*InitialMapName,
		bSaved ? TEXT("true") : TEXT("false")
	);

	return bSaved ? SaveObj : nullptr;
}
