// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/XRay.h"
#include "GameFramework/Actor.h"
#include "TestXRayActor.generated.h"

UCLASS()
class NINJAACADEMY_API ATestXRayActor : public AActor, public IXRay
{
	GENERATED_BODY()
	
public:
	ATestXRayActor();

	virtual void ActivateXRay() override;
	virtual void DeactivateXRay() override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Component")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(EditAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

};
