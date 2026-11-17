// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Disguise/Interface/DisguisableInterface.h"
#include "GameFramework/Character.h"
#include "Character/Highlightable.h"
#include "NAAnimalBase.generated.h"

class UAnimalCryingComponent;
class UAnimalHiComponent;
class UDisguiseDataAsset;

UCLASS()
class NINJAACADEMY_API ANAAnimalBase : public ACharacter
									 , public IDisguisableInterface
									 , public IHighlightable
{
	GENERATED_BODY()

public:
	ANAAnimalBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	virtual bool CanDisguise_Implementation(AActor* Player, FVector& OutLocation, FRotator& OutRotation) const override;
	virtual UDisguiseDataAsset* GetDisguiseDataAsset_Implementation() const override;
	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual bool CanBeBaseForCharacter(APawn* Pawn) const override;

public:
	UFUNCTION(BlueprintCallable)
	void StartHi();

	UFUNCTION(BlueprintCallable)
	void StartCrying();

private:
	void ApplyAnimalData();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UAnimalCryingComponent> CryingComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UAnimalHiComponent> HiComponent;

	UPROPERTY(EditDefaultsOnly, Category = "DataAsset")
	TObjectPtr<UDisguiseDataAsset> DisguiseDataAsset;
};
