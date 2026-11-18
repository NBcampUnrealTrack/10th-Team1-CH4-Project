// Copyright OneBee Studios. All rights reserved.

#include "AI/NAAnimalBase.h"

#include "DrawDebugHelpers.h"
#include "NAAIController.h"
#include "NinjaAcademy.h"

#include "Character/NACharacterMovementComponent.h"
#include "Component/AnimalCryingComponent.h"
#include "Component/AnimalHiComponent.h"
#include "Components/CapsuleComponent.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"

ANAAnimalBase::ANAAnimalBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UNACharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CryingComponent = CreateDefaultSubobject<UAnimalCryingComponent>(TEXT("CryingComponent"));
	HiComponent = CreateDefaultSubobject<UAnimalHiComponent>(TEXT("HiComponent"));

	AIControllerClass = ANAAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	GetCharacterMovement()->bUseRVOAvoidance = true;
	GetCharacterMovement()->AvoidanceConsiderationRadius = 200.f;
}

void ANAAnimalBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	ApplyAnimalData();

	// AI 길찾기 이동도 가속도를 써서 속도가 서서히 붙게 함 (끄면 출발하자마자 최고 속도)
	if (FNavMovementProperties* NavProperties = GetCharacterMovement()->GetNavMovementProperties())
	{
		NavProperties->bUseAccelerationForPaths = true;
	}

	UCharacterMovementComponent* Movement = GetCharacterMovement();

	// 최고 속도까지 약 0.25초 (MaxWalkSpeed는 ApplyAnimalData에서 정해짐, 기본 300 → 1200)
	// 너무 작으면 느린 속도로 오래 미끄러지듯 출발함 (100이면 300까지 3초)
	Movement->MaxAcceleration = Movement->MaxWalkSpeed * 4.f;
	Movement->BrakingDecelerationWalking = 1200.f;
	Movement->GroundFriction = 10.f;
}

void ANAAnimalBase::BeginPlay()
{
	Super::BeginPlay();

	// 캐릭터끼리의 충돌은 캡슐이 아니라 메시가 맡는다. (플레이어와 같은 방식)
	//  - 캡슐: Pawn 무시 → 다른 캐릭터의 캡슐과도 메시와도 캡슐로는 막히지 않음
	//  - 메시: Pawn 타입 + Pawn Block → NACharacterMovementComponent가 메시 모양으로 서로 막음
	// BP에 저장된 콜리전 값이 생성자 값을 덮어쓸 수 있어서, 플레이어처럼 BeginPlay에서 적용한다.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionObjectType(ECC_Pawn);
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	// 덜덜 떨리는 거 방지. 다른 캐릭터의 메시는 걸어서 오르지 않고 막히면 미끄러짐 (위에는 낙하로 착지)
	GetMesh()->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;
}

bool ANAAnimalBase::CanBeBaseForCharacter(APawn* Pawn) const
{
	// 항상 위에 올라설 수 있음 (부모는 캡슐의 Can Character Step Up On 값(기본 No)을 따라서, No면 올라서자마자 튕겨냄)
	return true;
}

void ANAAnimalBase::StartHi()
{
	if (HasAuthority() == true && HiComponent)
	{
		HiComponent->StartHi();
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

	// checkf(AnimalDataAsset, TEXT("AnimalDataAsset is null"));
	if (AnimalDataAsset == nullptr)
	{
		return;
	}

	GetCharacterMovement()->MaxWalkSpeed = AnimalDataAsset->DefaultSpeed;

	if (HiComponent)
	{
		UAnimMontage* Montage = AnimalDataAsset->HiMontage;
		if (Montage)
		{
			HiComponent->SetMontage(Montage);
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

bool ANAAnimalBase::CanDisguise_Implementation(AActor* Player, FVector& OutLocation, FRotator& OutRotation) const
{
	if (Player == nullptr || GetMesh()->GetSkeletalMeshAsset() == nullptr)
	{
		return false;
	}

	// 메시 에셋 전체를 감싸는 상자 (컴포넌트 Bounds는 Physics Asset 바디로 계산돼서 머리/꼬리만 감쌈 → 몸통이 벽에 겹침)
	// 변신하면 메시가 이 동물과 같은 메시 상대 회전으로 붙으므로 그 회전을 넘김
	const FBox MeshBox = GetMesh()->GetSkeletalMeshAsset()->GetBounds().GetBox();
	return FindFreeLocation(Player, MeshBox, GetMesh()->GetRelativeRotation().Quaternion(), OutLocation, OutRotation);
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
