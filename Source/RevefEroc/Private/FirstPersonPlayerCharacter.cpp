#include "FirstPersonPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

AFirstPersonPlayerCharacter::AFirstPersonPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessPlayer = EAutoReceiveInput::Player0;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// First-person rotation follows controller yaw
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	// Tuned character movement for natural acceleration, braking, jump, and air control
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->MaxWalkSpeed = WalkSpeed;
	MoveComp->MaxAcceleration = 1800.0f;
	MoveComp->BrakingDecelerationWalking = 2200.0f;
	MoveComp->GroundFriction = 7.0f;
	MoveComp->JumpZVelocity = 560.0f;
	MoveComp->AirControl = 0.35f;
	MoveComp->GravityScale = 1.35f;
	MoveComp->BrakingDecelerationFalling = 400.0f;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, BaseEyeHeightOffset));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetFieldOfView(BaseFOV);

	CurrentTargetSpeed = WalkSpeed;
}

void AFirstPersonPlayerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	// Apply a natural downward camera dip scaled by landing impact speed
	const float ImpactSpeed = FMath::Abs(GetVelocity().Z);
	const float NormalizedImpact = FMath::Clamp(ImpactSpeed / 900.0f, 0.0f, 1.0f);
	CurrentLandingDip = FMath::Max(CurrentLandingDip, NormalizedImpact * 18.0f);
}

void AFirstPersonPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::Escape))
	{
		UGameplayStatics::OpenLevel(this, TitleMapName);
		return;
	}

	// Mouse look
	float MouseX = 0.0f;
	float MouseY = 0.0f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	if (!FMath::IsNearlyZero(MouseX))
	{
		AddControllerYawInput(MouseX * LookSensitivity);
	}
	if (!FMath::IsNearlyZero(MouseY))
	{
		AddControllerPitchInput(-MouseY * LookSensitivity);
	}

	// Directional movement input (WASD + Arrow keys)
	float ForwardInput = 0.0f;
	float RightInput = 0.0f;
	float movenmentspeed = 1.0f;
	if (GetCharacterMovement()->IsMovingOnGround() && (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl)))
	{
		movenmentspeed=0.2f;
	}
	if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up))
	{
		ForwardInput += movenmentspeed;
	}
	if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down))
	{
		ForwardInput -= movenmentspeed;
	}
	if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right))
	{
		RightInput += movenmentspeed;
	}
	if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left))
	{
		RightInput -= movenmentspeed;
	}

	const bool bHasMoveInput = !FMath::IsNearlyZero(ForwardInput) || !FMath::IsNearlyZero(RightInput);
	const bool bShiftHeld = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
	const bool bCanSprint = !bStaminaExhausted && CurrentStamina > 0.0f;
	const bool bWantsSprint = bShiftHeld && ForwardInput > 0.0f && bCanSprint;

	// Stamina drain (15s max sprint) & regen (3s full recovery)
	if (bWantsSprint)
	{
		CurrentStamina = FMath::Max(0.0f, CurrentStamina - DeltaSeconds);
		if (CurrentStamina <= 0.0f)
		{
			bStaminaExhausted = true;
		}
	}
	else
	{
		const float RegenRate = MaxStamina / FMath::Max(0.1f, StaminaRegenDuration);
		CurrentStamina = FMath::Min(MaxStamina, CurrentStamina + RegenRate * DeltaSeconds);
		if (bStaminaExhausted && CurrentStamina >= MaxStamina)
		{
			bStaminaExhausted = false;
		}
	}

	// Dynamic speed curve: smoothly blend between WalkSpeed and SprintSpeed
	const float DesiredSpeed = bWantsSprint ? SprintSpeed : WalkSpeed;
	CurrentTargetSpeed = FMath::FInterpTo(CurrentTargetSpeed, DesiredSpeed, DeltaSeconds, SpeedInterpRate);
	GetCharacterMovement()->MaxWalkSpeed = CurrentTargetSpeed;

	if (bHasMoveInput)
	{
		const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
		const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(ForwardDir, ForwardInput);
		AddMovementInput(RightDir, RightInput);
	}

	// Jumping (Space)
	const bool bJumpDown = PC->IsInputKeyDown(EKeys::SpaceBar);
	if (bJumpDown && !bWasJumpPressed)
	{
		Jump();
	}
	else if (!bJumpDown && bWasJumpPressed)
	{
		StopJumping();
	}
	bWasJumpPressed = bJumpDown;

	// Natural dynamic camera curves (FOV kick + head-bob + landing dip recovery)
	const FVector Vel = GetVelocity();
	const float HorizontalSpeed = FVector(Vel.X, Vel.Y, 0.0f).Size();
	const bool bIsGrounded = GetCharacterMovement()->IsMovingOnGround();

	// Smooth sprint FOV curve
	const float SprintAlpha = FMath::Clamp(
		(HorizontalSpeed - WalkSpeed) / FMath::Max(1.0f, SprintSpeed - WalkSpeed),
		0.0f,
		1.0f
	);
	const float TargetFOV = FMath::Lerp(BaseFOV, SprintFOV, SprintAlpha);
	const float NewFOV = FMath::FInterpTo(FirstPersonCamera->FieldOfView, TargetFOV, DeltaSeconds, FOVInterpRate);
	FirstPersonCamera->SetFieldOfView(NewFOV);

	// Smooth head-bob curve scaled by speed and damped when airborne or idle
	const float SpeedFactor = FMath::Clamp(HorizontalSpeed / FMath::Max(1.0f, WalkSpeed), 0.0f, 1.4f);
	const float TargetBobWeight = (bIsGrounded && HorizontalSpeed > 20.0f) ? FMath::Clamp(SpeedFactor, 0.0f, 1.0f) : 0.0f;
	CurrentBobWeight = FMath::FInterpTo(CurrentBobWeight, TargetBobWeight, DeltaSeconds, 8.0f);

	const float BobFreq = FMath::Lerp(BobFrequencyWalk, BobFrequencySprint, SprintAlpha);
	if (CurrentBobWeight > 0.01f)
	{
		BobPhase += DeltaSeconds * BobFreq;
	}

	// Smooth landing dip recovery
	CurrentLandingDip = FMath::FInterpTo(CurrentLandingDip, 0.0f, DeltaSeconds, LandingDipRecoveryRate);

	const float BobZ = FMath::Sin(BobPhase) * BobAmplitudeVertical * CurrentBobWeight;
	const float BobY = FMath::Cos(BobPhase * 0.5f) * BobAmplitudeHorizontal * CurrentBobWeight;
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, BobY, BaseEyeHeightOffset + BobZ - CurrentLandingDip));
}
