// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Disguise/Interface/DisguisableInterface.h"
#include "NAAnimalBase.generated.h"

class UAnimalCryingComponent;
class UAnimalEatingComponent;
class UDisguiseDataAsset;

UCLASS()
class NINJAACADEMY_API ANAAnimalBase : public ACharacter, public IDisguisableInterface
{
	GENERATED_BODY()

public:
	ANAAnimalBase();

public:
	virtual bool CanDisguise_Implementation() const override;
	virtual UDisguiseDataAsset* GetDisguiseDataAsset_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	
public:
	UFUNCTION(BlueprintCallable)
	void StartEating();

	UFUNCTION(BlueprintCallable)
	void StartCrying();

private:
	void ApplyAnimalData();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UAnimalCryingComponent> CryingComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UAnimalEatingComponent> EatingComponent;

	UPROPERTY(EditDefaultsOnly, Category = "DataAsset")
	TObjectPtr<UDisguiseDataAsset> DisguiseDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float DefaultSpeed = 300.f;

};
