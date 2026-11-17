// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AnimalHiComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NINJAACADEMY_API UAnimalHiComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UAnimalHiComponent();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(Server, Reliable)
	void ServerRPCStartHi();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCPlayEffect();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	void StartHi();
	void FinishHi();
	bool IsHi() const { return bIsHi; }

	UAnimMontage* GetMontage() const { return HiMontage; }
	void SetMontage(UAnimMontage* MontageData) { HiMontage = MontageData; }
	void OnMontageFinished(UAnimMontage* Montage, bool bInterrupted);

protected:
	UPROPERTY(Replicated)
	TObjectPtr<UAnimMontage> HiMontage;

private:
	TWeakObjectPtr<ACharacter> CachedOwner = nullptr;
	FTimerHandle HiTimerHandle;
	bool bIsHi = false;
	bool bIsPlayingMontage = false;
};
