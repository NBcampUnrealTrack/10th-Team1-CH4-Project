// Copyright OneBee Studios. All rights reserved.


#include "AI/NAAnimalBase.h"
#include "NAAIController.h"
#include "NinjaAcademy.h"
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

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
}

void ANAAnimalBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	ApplyAnimalData();
}

void ANAAnimalBase::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() == true)
	{
		GetCharacterMovement()->AvoidanceConsiderationRadius = 200.f;
		GetCharacterMovement()->SetAvoidanceEnabled(true);
	}
}

void ANAAnimalBase::StartEating()
{
	if (HasAuthority() == true && EatingComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("StartEating Called"));
		EatingComponent->StartEating();
	}
}

void ANAAnimalBase::StartCrying()
{
	if (HasAuthority() == true && CryingComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("StartCrying Called"));
		CryingComponent->StartCrying();
	}
}

void ANAAnimalBase::ApplyAnimalData()
{
	UDisguiseAnimalDataAsset* AnimalDataAsset = Cast<UDisguiseAnimalDataAsset>(DisguiseDataAsset);

	//checkf(AnimalDataAsset, TEXT("AnimalDataAsset is null"));
	if (AnimalDataAsset == nullptr)
	{
		return;
	}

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

void ANAAnimalBase::HighlightActor()
{
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(CUSTOM_STENCIL_HIGHLIGHT);
}

void ANAAnimalBase::UnHighlightActor()
{
	GetMesh()->SetRenderCustomDepth(false);
}



