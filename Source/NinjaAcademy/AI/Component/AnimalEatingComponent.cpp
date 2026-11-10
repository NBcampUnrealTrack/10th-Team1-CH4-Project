// Copyright OneBee Studios. All rights reserved.


#include "AI/Component/AnimalEatingComponent.h"
#include "GameFramework/Character.h"
#include "Animation/AnimMontage.h"
#include "Net/UnrealNetwork.h"

UAnimalEatingComponent::UAnimalEatingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UAnimalEatingComponent::BeginPlay()
{
	Super::BeginPlay();

	CachedOwner = GetOwner<ACharacter>();
}

void UAnimalEatingComponent::ServerRPCStartEating_Implementation()
{
	if (bIsEating == true)
	{
		return;
	}

	MulticastRPCPlayEffect();
}

void UAnimalEatingComponent::MulticastRPCPlayEffect_Implementation()
{
	if (CachedOwner.IsValid() == false)
	{
		return;
	}

	bIsEating = true;
	bIsPlayingMontage = false;

	if (IsValid(EatMontage) == true)
	{
		if (UAnimInstance* AnimInstance = CachedOwner->GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(EatMontage);
			bIsPlayingMontage = true;
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &UAnimalEatingComponent::OnMontageFinished);
			AnimInstance->Montage_SetEndDelegate(EndDelegate, EatMontage);
		}
	}

	FinishEating();
}

void UAnimalEatingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, EatMontage);
}

void UAnimalEatingComponent::StartEating()
{
	if (CachedOwner.IsValid() == false || bIsEating == true)
	{
		return;
	}

	if (CachedOwner->HasAuthority() == true)
	{
		MulticastRPCPlayEffect();
	}
	else
	{
		ServerRPCStartEating();
	}
}

void UAnimalEatingComponent::FinishEating()
{
	if (bIsPlayingMontage == false)
	{
		bIsEating = false;
	}
}

void UAnimalEatingComponent::OnMontageFinished(UAnimMontage* Montage, bool bInterrupted)
{
	bIsPlayingMontage = false;
	FinishEating();
}



