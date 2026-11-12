// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AnimalCryingComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NINJAACADEMY_API UAnimalCryingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UAnimalCryingComponent();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(Server, Reliable)
	void ServerRPCStartCrying();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCPlayEffect();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	void StartCrying();
	void FinishCrying();

	bool IsCrying() const { return bIsCrying; }

	UAnimMontage* GetMontage() const { return CryMontage; }
	void SetMontage(UAnimMontage* MontageData) { CryMontage = MontageData; }
	void SetSound(USoundBase* SoundData) { CrySound = SoundData; }

	void OnMontageFinished(UAnimMontage* Montage, bool bInterrupted);
	void OnAudioFinished(UAudioComponent* AudioComponent);

protected:
	UPROPERTY(Replicated)
	TObjectPtr<UAnimMontage> CryMontage;

	UPROPERTY(Replicated)
	TObjectPtr<USoundBase> CrySound;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crying")
	TObjectPtr<UAudioComponent> CryAudioComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	float CryMaxDistance = 500.0f;

private:
	TWeakObjectPtr<ACharacter> CachedOwner = nullptr;
	FTimerHandle CryingTimerHandle;
	bool bIsCrying = false;
	bool bIsPlayingMontage = false;
	bool bIsPlayingSound = false;
};
