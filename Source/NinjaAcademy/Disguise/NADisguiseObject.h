// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/DisguisableInterface.h"
#include "Character/Highlightable.h"
#include "NADisguiseObject.generated.h"

class UDisguiseDataAsset;

UCLASS()
class NINJAACADEMY_API ANADisguiseObject : public AActor
										 , public IDisguisableInterface
										 , public IHighlightable
{
	GENERATED_BODY()
	
public:	
	ANADisguiseObject();

public:
	virtual bool CanDisguise_Implementation(AActor* Player, FVector& OutLocation, FRotator& OutRotation) const override;
	virtual UDisguiseDataAsset* GetDisguiseDataAsset_Implementation() const override;
	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;

	FORCEINLINE UStaticMeshComponent* GetStaticMeshComponent() const { return StaticMesh; }

protected:
	virtual void BeginPlay() override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> StaticMesh;

	UPROPERTY(EditDefaultsOnly, Category = "DataAsset")
	TObjectPtr<UDisguiseDataAsset> DisguiseDataAsset;
};
