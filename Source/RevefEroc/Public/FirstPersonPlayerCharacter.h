#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FirstPersonPlayerCharacter.generated.h"

class UCameraComponent;

UCLASS()
class REVEFEROC_API AFirstPersonPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AFirstPersonPlayerCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void Landed(const FHitResult& Hit) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	// Movement speeds (cm/s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Speed")
	float WalkSpeed = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Speed")
	float SprintSpeed = 850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Speed")
	float SpeedInterpRate = 8.0f;

	// Stamina (seconds of sprint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Stamina")
	float MaxStamina = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Stamina")
	float StaminaRegenDuration = 3.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement|Stamina")
	float CurrentStamina = 15.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement|Stamina")
	bool bStaminaExhausted = false;

	UFUNCTION(BlueprintPure, Category = "Movement|Stamina")
	float GetCurrentStamina() const { return CurrentStamina; }

	UFUNCTION(BlueprintPure, Category = "Movement|Stamina")
	float GetStaminaNormalized() const { return MaxStamina > 0.0f ? FMath::Clamp(CurrentStamina / MaxStamina, 0.0f, 1.0f) : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Movement|Stamina")
	bool IsStaminaExhausted() const { return bStaminaExhausted; }

	// Mouse look sensitivity
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Look")
	float LookSensitivity = 0.7f;

	// Dynamic camera feel (curves)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float BaseFOV = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float SprintFOV = 102.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float FOVInterpRate = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float BaseEyeHeightOffset = 64.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float BobFrequencyWalk = 9.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float BobFrequencySprint = 13.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float BobAmplitudeVertical = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float BobAmplitudeHorizontal = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Curves")
	float LandingDipRecoveryRate = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	FName TitleMapName = TEXT("L_TitleScreen");

private:
	float BobPhase = 0.0f;
	float CurrentBobWeight = 0.0f;
	float CurrentLandingDip = 0.0f;
	float CurrentTargetSpeed = 500.0f;
	bool bWasJumpPressed = false;
};
