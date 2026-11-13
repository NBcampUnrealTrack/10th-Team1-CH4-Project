// Copyright OneBee Studios. All rights reserved.


#include "AI/NAAnimalBase.h"
#include "NAAIController.h"
#include "NinjaAcademy.h"
#include "Character/NACharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Component/AnimalCryingComponent.h"
#include "Component/AnimalEatingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"

ANAAnimalBase::ANAAnimalBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UNACharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CryingComponent = CreateDefaultSubobject<UAnimalCryingComponent>(TEXT("CryingComponent"));
	EatingComponent = CreateDefaultSubobject<UAnimalEatingComponent>(TEXT("EatingComponent"));

	AIControllerClass = ANAAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);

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

	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

bool ANAAnimalBase::CanBeBaseForCharacter(APawn* Pawn) const
{
	return Super::CanBeBaseForCharacter(Pawn);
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

	//checkf(AnimalDataAsset, TEXT("AnimalDataAsset is null"));
	if (AnimalDataAsset == nullptr)
	{
		return;
	}

	GetCharacterMovement()->MaxWalkSpeed = AnimalDataAsset->DefaultSpeed;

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

bool ANAAnimalBase::CanDisguise_Implementation(AActor* Player) const
{
	if (Player == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Player is Invalid"));
		return false;
	}

	const FBoxSphereBounds Bounds = GetMesh()->Bounds;
	FVector BoxExtent = Bounds.BoxExtent;
	FVector CenterLocation = Player->GetActorLocation();
	FQuat QuatRotation = Player->GetActorRotation().Quaternion();

	TArray<FOverlapResult> OverlapResults;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Player);

	bool bIsOverlapeed = GetWorld()->OverlapMultiByChannel
	(
		OverlapResults,
		CenterLocation,
		QuatRotation,
		ECollisionChannel::ECC_Pawn,
		FCollisionShape::MakeBox(BoxExtent),
		Params
	);
	
	if (bIsOverlapeed)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, FString::Printf(TEXT("OverlapSomething")));
		return false;
	}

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



