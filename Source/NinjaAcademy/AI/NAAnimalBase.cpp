// Copyright OneBee Studios. All rights reserved.


#include "AI/NAAnimalBase.h"
#include "NAAIController.h"
#include "Component/AnimalCryingComponent.h"
#include "Component/AnimalEatingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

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



