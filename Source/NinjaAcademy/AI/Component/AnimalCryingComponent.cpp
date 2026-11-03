// Copyright OneBee Studios. All rights reserved.


#include "AI/Component/AnimalCryingComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

UAnimalCryingComponent::UAnimalCryingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}


void UAnimalCryingComponent::BeginPlay()
{
	Super::BeginPlay();

	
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
	bIsCrying = true;

	if (IsValid(CryMontage) == false)
	{
		return;
	}

	ACharacter* Owner = GetOwner<ACharacter>();
	float MontageDuration = Owner->PlayAnimMontage(CryMontage);

	GetWorld()->GetTimerManager().SetTimer(CryingTimerHandle, this, &UAnimalCryingComponent::FinishCrying, MontageDuration, false);

	if (IsValid(CrySound) == false)
	{
		return;
	}
	UGameplayStatics::SpawnSoundAtLocation(this, CrySound, Owner->GetActorLocation());
}

void UAnimalCryingComponent::StartCrying()
{
	if (bIsCrying == true)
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
		ServerRPCStartCrying();
	}
}

void UAnimalCryingComponent::FinishCrying()
{
	bIsCrying = false;
}



