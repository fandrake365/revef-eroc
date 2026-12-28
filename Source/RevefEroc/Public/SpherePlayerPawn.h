#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SpherePlayerPawn.generated.h"

class UCameraComponent;
class UCurveFloat;
class USphereComponent;
class USpringArmComponent;
class UStaticMeshComponent;

UCLASS()
class REVEFEROC_API ASpherePlayerPawn : public APawn
{
	GENERATED_BODY()

public:
	ASpherePlayerPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SphereMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	// --- Movement & Sprint (Shift) ---

	/** Base ground walking speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "50.0"))
	float MoveSpeed = 600.0f;

	/** Peak sprinting speed when holding Shift (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "100.0"))
	float SprintSpeed = 1050.0f;

	/** Time in seconds to build full sprint momentum along SprintBlendCurve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "0.05"))
	float SprintRampUpTime = 0.50f;

	/** Time in seconds to decay sprint momentum after releasing Shift. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "0.05"))
	float SprintRampDownTime = 0.38f;

	/** Base walking horizontal acceleration (cm/s^2) before curve modulation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "100.0"))
	float BaseAcceleration = 2200.0f;

	/** Peak sprinting horizontal acceleration (cm/s^2) before curve modulation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "100.0"))
	float SprintAcceleration = 3000.0f;

	/** Base ground braking deceleration (cm/s^2) when no movement key is pressed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "100.0"))
	float BaseDeceleration = 1900.0f;

	/** Braking deceleration while sprinting (lower for natural momentum carry-through). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "100.0"))
	float SprintDeceleration = 1400.0f;

	/** Speed retention ratio during a sharp 180-degree direction reversal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float TurnMomentumRetention = 0.55f;

	/** Rate at which sharp pivots bleed built-up sprint progress (units/sec). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint", meta = (ClampMin = "0.0"))
	float PivotSprintBleedRate = 2.6f;

	// --- Jump & Gravity ---

	/** Base upward jump impulse velocity (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "100.0"))
	float JumpZVelocity = 680.0f;

	/** Subtle jump height lift multiplier at full sprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "1.0", ClampMax = "1.5"))
	float SprintJumpZMultiplier = 1.07f;

	/** Base downward gravity acceleration (cm/s^2) before JumpGravityCurve modulation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "100.0"))
	float BaseGravity = 1650.0f;

	/** Maximum downward falling speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "200.0"))
	float TerminalFallSpeed = 2400.0f;

	/** Grace period (seconds) after leaving a ledge where jumping is still permitted. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float CoyoteTimeDuration = 0.14f;

	/** Pre-landing window (seconds) to buffer an early jump press until touchdown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float JumpBufferDuration = 0.14f;

	/** Multiplier applied to upward velocity when Space is released early for variable jump height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float JumpCutVelocityMultiplier = 0.52f;

	/** Extra gravity multiplier while rising after releasing Space early. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "1.0"))
	float EarlyReleaseGravityMultiplier = 1.75f;

	/** Vertical speed band around zero treated as the jump apex. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "10.0"))
	float ApexVelocityThreshold = 130.0f;

	/** Base horizontal steering control multiplier while airborne. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AirControlFactor = 0.42f;

	/** Multiplier to air control near the jump apex for crisp mid-air adjustments. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "1.0", ClampMax = "2.5"))
	float ApexAirControlBoost = 1.35f;

	/** Minimum floor impact normal Z considered walkable ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Jump", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float WalkableFloorZ = 0.65f;

	// --- Camera Sprint Feedback ---

	/** Base camera field of view while idle/walking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Sprint", meta = (ClampMin = "50.0", ClampMax = "120.0"))
	float BaseFOV = 90.0f;

	/** Target camera field of view at full sprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Sprint", meta = (ClampMin = "50.0", ClampMax = "130.0"))
	float SprintFOV = 99.0f;

	/** Interpolation speed for camera FOV transitions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Sprint", meta = (ClampMin = "1.0"))
	float FOVInterpSpeed = 8.0f;

	// --- Optional Designer Curve Assets (analytical fallbacks used when null) ---

	/** Maps linear sprint progress [0, 1] -> curved speed blend [0, 1]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Curves")
	TObjectPtr<UCurveFloat> SprintBlendCurve = nullptr;

	/** Maps normalized horizontal speed [0, 1] -> acceleration multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Curves")
	TObjectPtr<UCurveFloat> AccelerationCurve = nullptr;

	/** Maps normalized horizontal speed [0, 1] -> braking deceleration multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Curves")
	TObjectPtr<UCurveFloat> DecelerationCurve = nullptr;

	/** Maps alignment [0 = 180 deg turn, 1 = straight] -> momentum retention [0, 1]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Curves")
	TObjectPtr<UCurveFloat> TurnPenaltyCurve = nullptr;

	/** Maps normalized vertical velocity (Vz / JumpZVelocity) [-1.5, 1.0] -> gravity multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Curves")
	TObjectPtr<UCurveFloat> JumpGravityCurve = nullptr;

	// --- Navigation ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	FName TitleMapName = TEXT("L_TitleScreen");

	// --- Blueprint State Queries ---

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsGrounded() const { return bIsGrounded; }

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSprinting() const { return bSprintingHeld && CurvedSprintAlpha > 0.05f; }

	UFUNCTION(BlueprintPure, Category = "Movement")
	float GetSprintAlpha() const { return CurvedSprintAlpha; }

	UFUNCTION(BlueprintPure, Category = "Movement")
	float GetNormalizedSpeed() const;

private:
	float EvaluateSprintBlendCurve(float LinearProgress) const;
	float EvaluateAccelerationCurve(float SpeedRatio) const;
	float EvaluateDecelerationCurve(float SpeedRatio) const;
	float EvaluateTurnPenaltyCurve(float Alignment01) const;
	float EvaluateJumpGravityCurve(float NormalizedVelZ) const;

	bool CheckGrounded(FHitResult& OutGroundHit) const;
	bool TryExecuteJump();
	void UpdateHorizontalMovement(float DeltaSeconds, const FVector& InputDir, bool bWantsSprint);
	void UpdateVerticalMovement(float DeltaSeconds, bool bJumpPressed, bool bJumpHeld, bool bJumpReleased);
	void ApplySweptMovement(float DeltaSeconds);

	FVector HorizontalVelocity = FVector::ZeroVector;
	float VerticalVelocity = 0.0f;

	bool bIsGrounded = false;
	bool bSprintingHeld = false;
	bool bHasJumpedThisAirborne = false;
	bool bJumpCutApplied = false;

	float SprintProgress = 0.0f;
	float CurvedSprintAlpha = 0.0f;
	float CoyoteTimeRemaining = 0.0f;
	float JumpBufferTimeRemaining = 0.0f;
};
