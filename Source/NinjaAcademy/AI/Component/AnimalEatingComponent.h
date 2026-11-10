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

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	void StartEating();
	void FinishEating();
	bool IsEating() const { return bIsEating; }

	UAnimMontage* GetMontage() const { return EatMontage; }
	void SetMontage(UAnimMontage* MontageData) { EatMontage = MontageData; }
	void OnMontageFinished(UAnimMontage* Montage, bool bInterrupted);

protected:
	UPROPERTY(Replicated)
	TObjectPtr<UAnimMontage> EatMontage;

private:
	TWeakObjectPtr<ACharacter> CachedOwner = nullptr;
	FTimerHandle EatingTimerHandle;
	bool bIsEating = false;
	bool bIsPlayingMontage = false;
};
