// Copyright OneBee Studios. All rights reserved.


#include "AI/Component/AnimalEatingComponent.h"
#include "GameFramework/Character.h"
#include "Animation/AnimMontage.h"

UAnimalEatingComponent::UAnimalEatingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UAnimalEatingComponent::BeginPlay()
{
	Super::BeginPlay();

	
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
	bIsEating = true;

	if (IsValid(EatMontage) == false)
	{
		return;
	}

	ACharacter* Owner = GetOwner<ACharacter>();
	float MontageDuration = Owner->PlayAnimMontage(EatMontage);

	GetWorld()->GetTimerManager().SetTimer(EatingTimerHandle, this, &UAnimalEatingComponent::FinishEating, MontageDuration, false);
}

void UAnimalEatingComponent::StartEating()
{
	if (bIsEating == true)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return;
	}

	if (Owner->HasAuthority() == true)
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
	bIsEating = false;
}



