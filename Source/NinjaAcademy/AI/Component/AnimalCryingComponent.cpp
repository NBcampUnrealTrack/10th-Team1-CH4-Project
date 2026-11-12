// Copyright OneBee Studios. All rights reserved.


#include "AI/Component/AnimalCryingComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundAttenuation.h"

UAnimalCryingComponent::UAnimalCryingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}


void UAnimalCryingComponent::BeginPlay()
{
	Super::BeginPlay();

	CachedOwner = GetOwner<ACharacter>();
}

void UAnimalCryingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, CryMontage);
	DOREPLIFETIME(ThisClass, CrySound);
}

void UAnimalCryingComponent::ServerRPCStartCrying_Implementation()
{
	if (bIsCrying == true)
	{
		return;
	}

	MulticastRPCPlayEffect();
}

void UAnimalCryingComponent::MulticastRPCPlayEffect_Implementation()
{
	if (CachedOwner.IsValid() == false)
	{
		return;
	}

	bIsCrying = true;
	bIsPlayingMontage = false;
	bIsPlayingSound = false;

	if (IsValid(CryMontage) == true)
	{
		if (UAnimInstance* AnimInstance = CachedOwner->GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(CryMontage);
			bIsPlayingMontage = true;
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &UAnimalCryingComponent::OnMontageFinished);
			AnimInstance->Montage_SetEndDelegate(EndDelegate, CryMontage);
		}
	}

	CryAudioComponent = nullptr;
	if (IsValid(CrySound) == true)
	{
		FSoundAttenuationSettings AttenuationSettings;
		AttenuationSettings.bAttenuate = true;
		AttenuationSettings.AttenuationShape = EAttenuationShape::Sphere;
		AttenuationSettings.AttenuationShapeExtents.X = CryMaxDistance;
		AttenuationSettings.FalloffDistance = CryMaxDistance;

		CryAudioComponent = UGameplayStatics::SpawnSoundAttached(CrySound, CachedOwner->GetMesh(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 0.1f, 1.0f, 0.0f);
		if (IsValid(CryAudioComponent) == true)
		{
			bIsPlayingSound = true;
			CryAudioComponent->AdjustAttenuation(AttenuationSettings);
			CryAudioComponent->OnAudioFinishedNative.AddUObject(this, &UAnimalCryingComponent::OnAudioFinished);
		}
	}

	FinishCrying();
}

void UAnimalCryingComponent::StartCrying()
{
	if (bIsCrying == true)
	{
		return;
	}

	if (CachedOwner.IsValid() == false)
	{
		return;
	}

	if (CachedOwner->HasAuthority() == true)
	{
		MulticastRPCPlayEffect();
	}
	else
	{
		ServerRPCStartCrying();
	}
}

void UAnimalCryingComponent::FinishCrying()
{
	if (bIsPlayingMontage == false && bIsPlayingSound == false)
	{
		bIsCrying = false;
	}
}

void UAnimalCryingComponent::OnMontageFinished(UAnimMontage* Montage, bool bInterrupted)
{
	bIsPlayingMontage = false;
	FinishCrying();
}

void UAnimalCryingComponent::OnAudioFinished(UAudioComponent* AudioComponent)
{
	if (CryAudioComponent != AudioComponent)
	{
		return;
	}

	bIsPlayingSound = false;
	CryAudioComponent = nullptr;
	FinishCrying();
}





