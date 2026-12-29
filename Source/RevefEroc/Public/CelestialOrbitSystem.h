#pragma once
#include "Math/UnrealMathUtility.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestialOrbitSystem.generated.h"


class UDirectionalLightComponent;
class UStaticMeshComponent;

UCLASS()
class REVEFEROC_API ACelestialOrbitSystem : public AActor
{
	GENERATED_BODY()

public:
	ACelestialOrbitSystem();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> OrbitingSunMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> OrbitingMoonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> OrbitLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
	float OrbitRadius = 3800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
	float OrbitHeight = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
	float OrbitSpeedRadPerSec = 0.32f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sky")
	FLinearColor SunSkyColor = FLinearColor(1.0f, 0.42f, 0.08f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sky")
	FLinearColor MoonSkyColor = FLinearColor(0.14f, 0.04f, 0.24f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sky")
	float SkyBlendSpeed = 3.5f;

private:
	float OrbitAngle = PI/2;
	float CurrentSunBlend = 0.5f;
};
