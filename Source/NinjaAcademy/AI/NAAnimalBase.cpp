// Copyright OneBee Studios. All rights reserved.


#include "AI/NAAnimalBase.h"
#include "NAAIController.h"
#include "Component/AnimalCryingComponent.h"
#include "Component/AnimalEatingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"

ANAAnimalBase::ANAAnimalBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CryingComponent = CreateDefaultSubobject<UAnimalCryingComponent>(TEXT("CryingComponent"));
	EatingComponent = CreateDefaultSubobject<UAnimalEatingComponent>(TEXT("EatingComponent"));

	AIControllerClass = ANAAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCharacterMovement()->MaxWalkSpeed = DefaultSpeed;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
}

void ANAAnimalBase::BeginPlay()
{
	Super::BeginPlay();
	
}

void ANAAnimalBase::StartEating()
{
	if (HasAuthority() == true && EatingComponent)
	{
		EatingComponent->StartEating();
	}
}

void ANAAnimalBase::StartCrying()
{
	if (HasAuthority() == true && CryingComponent)
	{
		CryingComponent->StartCrying();
	}
}

void ANAAnimalBase::ApplyAnimalData()
{
	UDisguiseAnimalDataAsset* AnimalDataAsset = Cast<UDisguiseAnimalDataAsset>(DisguiseDataAsset);

	check(AnimalDataAsset);

	if (EatingComponent)
	{
		UAnimMontage* Montage = AnimalDataAsset->EatMontage;
		if (Montage)
		{
			EatingComponent->SetMontage(Montage);
		}
	}

	if (CryingComponent)
	{
		UAnimMontage* Montage = AnimalDataAsset->CryMontage;
		if (Montage)
		{
			CryingComponent->SetMontage(Montage);
		}

		USoundBase* Sound = AnimalDataAsset->CrySound;
		if (Sound)
		{
			CryingComponent->SetSound(Sound);
		}
	}
}

bool ANAAnimalBase::CanDisguise_Implementation() const
{
	return true;
}

UDisguiseDataAsset* ANAAnimalBase::GetDisguiseDataAsset_Implementation() const
{
	return DisguiseDataAsset;
}



