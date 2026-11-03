// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NAAnimalBase.generated.h"

class UAnimalCryingComponent;
class UAnimalEatingComponent;

UCLASS()
class NINJAACADEMY_API ANAAnimalBase : public ACharacter
{
	GENERATED_BODY()

public:
	ANAAnimalBase();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable)
	void StartEating();

	UFUNCTION(BlueprintCallable)
	void StartCrying();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UAnimalCryingComponent> CryingComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UAnimalEatingComponent> EatingComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float DefaultSpeed = 300.f;

};
