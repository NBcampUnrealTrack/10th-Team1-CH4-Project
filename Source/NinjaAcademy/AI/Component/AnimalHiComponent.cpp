// Copyright OneBee Studios. All rights reserved.


#include "AI/Component/AnimalHiComponent.h"
#include "GameFramework/Character.h"
#include "Animation/AnimMontage.h"
#include "Net/UnrealNetwork.h"

UAnimalHiComponent::UAnimalHiComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UAnimalHiComponent::BeginPlay()
{
	Super::BeginPlay();

	CachedOwner = GetOwner<ACharacter>();
}

void UAnimalHiComponent::ServerRPCStartHi_Implementation()
{
	if (bIsHi == true)
	{
		return;
	}

	MulticastRPCPlayEffect();
}

void UAnimalHiComponent::MulticastRPCPlayEffect_Implementation()
{
	if (CachedOwner.IsValid() == false)
	{
		return;
	}

	bIsHi = true;
	bIsPlayingMontage = false;

	if (IsValid(HiMontage) == true)
	{
		if (UAnimInstance* AnimInstance = CachedOwner->GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(HiMontage);
			bIsPlayingMontage = true;
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &UAnimalHiComponent::OnMontageFinished);
			AnimInstance->Montage_SetEndDelegate(EndDelegate, HiMontage);
		}
	}

	FinishHi();
}

void UAnimalHiComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, HiMontage);
}

void UAnimalHiComponent::StartHi()
{
	if (CachedOwner.IsValid() == false || bIsHi == true)
	{
		return;
	}

	if (CachedOwner->HasAuthority() == true)
	{
		MulticastRPCPlayEffect();
	}
	else
	{
		ServerRPCStartHi();
	}
}

void UAnimalHiComponent::FinishHi()
{
	if (bIsPlayingMontage == false)
	{
		bIsHi = false;
	}
}

void UAnimalHiComponent::OnMontageFinished(UAnimMontage* Montage, bool bInterrupted)
{
	bIsPlayingMontage = false;
	FinishHi();
}



