// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/Highlightable.h"
#include "GameFramework/Actor.h"
#include "TestHighlightActor.generated.h"

UCLASS()
class NINJAACADEMY_API ATestHighlightActor : public AActor, public IHighlightable
{
	GENERATED_BODY()
	
public:
	ATestHighlightActor();

	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Component")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(EditAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> MeshComponent;
};
