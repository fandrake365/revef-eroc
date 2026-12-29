#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OminousSunActor.generated.h"

class UDirectionalLightComponent;
class UStaticMeshComponent;

UCLASS()
class REVEFEROC_API AOminousSunActor : public AActor
{
	GENERATED_BODY()

public:
	AOminousSunActor();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SunMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OminousSun")
	float BaseChaseSpeed = 500.0f;
// Sun is supposed to initialize as immovable to activate by later trigger
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OminousSun")
	float MaxChaseSpeed = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OminousSun")
	float FarDistance = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OminousSun")
	float MinDistanceToPlayer = 280.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OminousSun")
	float DesiredHeightAbovePlayer = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OminousSun")
	FRotator SpinRate = FRotator(9.0f, 18.0f, 2.0f);
};
