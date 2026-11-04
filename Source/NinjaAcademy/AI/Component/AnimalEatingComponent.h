// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AnimalEatingComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NINJAACADEMY_API UAnimalEatingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UAnimalEatingComponent();

protected:
	virtual void BeginPlay() override;


public:
	UFUNCTION(Server, Reliable)
	void ServerRPCStartEating();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCPlayEffect();

	void StartEating();
	void FinishEating();
	bool IsEating() const { return bIsEating; }

	UAnimMontage* GetMontage() const { return EatMontage; }
	void SetMontage(UAnimMontage* MontageData) { EatMontage = MontageData; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Eating")
	TObjectPtr<UAnimMontage> EatMontage;

	bool bIsEating = false;

private:
	FTimerHandle EatingTimerHandle;
};
