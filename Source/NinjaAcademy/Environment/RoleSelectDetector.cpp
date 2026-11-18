// Copyright OneBee Studios. All rights reserved.

#include "Environment/RoleSelectDetector.h"

#include "Character/NAPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Core/NAPlayerState.h"

ARoleSelectDetector::ARoleSelectDetector()
{
	PrimaryActorTick.bCanEverTick = false;

	BoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComponent"));
	SetRootComponent(BoxComponent);

	BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BoxComponent->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	BoxComponent->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	BoxComponent->SetGenerateOverlapEvents(true);
}

void ARoleSelectDetector::BeginPlay()
{
	Super::BeginPlay();

	BoxComponent->OnComponentBeginOverlap.AddDynamic(this, &ARoleSelectDetector::OnDetectorBeginOverlap);
}

void ARoleSelectDetector::OnDetectorBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// 캐릭터 생성/빙의는 서버만 할 수 있음
	if (HasAuthority() == false || CharacterClass == nullptr)
	{
		return;
	}

	ANAPlayerCharacter* Character = Cast<ANAPlayerCharacter>(Other);
	if (Character == nullptr || Character->IsPlayerControlled() == false)
	{
		return;
	}

	// 이미 그 캐릭터면 무시 (바뀐 캐릭터가 이 상자 안에서 생겨나도 다시 안 바뀜)
	if (Character->IsA(CharacterClass))
	{
		return;
	}

	// 변신 중이면 무시 (변신 상태/준비 상태가 꼬이지 않게, 변신을 풀고 들어와야 바뀜)
	const ANAPlayerState* NAPlayerState = Character->GetPlayerState<ANAPlayerState>();
	if (NAPlayerState == nullptr || NAPlayerState->IsDisguising())
	{
		return;
	}

	// 오버랩은 캐릭터가 움직이는 도중에 불려서, 여기서 바로 없애면 이동 처리 중에 사라짐 → 다음 틱에 바꿈
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, WeakCharacter = TWeakObjectPtr<ANAPlayerCharacter>(Character)]()
	{
		if (WeakCharacter.IsValid())
		{
			ChangeCharacter(WeakCharacter.Get());
		}
	}));
}

void ARoleSelectDetector::ChangeCharacter(ANAPlayerCharacter* OldCharacter)
{
	AController* Controller = OldCharacter->GetController();
	if (Controller == nullptr || OldCharacter->IsA(CharacterClass))
	{
		return;
	}

	// 같은 자리, 같은 방향에 새 캐릭터 (캡슐 크기가 달라 겹치면 엔진이 살짝 옮겨서라도 생성)
	const FVector Location = OldCharacter->GetActorLocation();
	const FRotator Rotation = OldCharacter->GetActorRotation();

	Controller->UnPossess();
	OldCharacter->Destroy();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ANAPlayerCharacter* NewCharacter = GetWorld()->SpawnActor<ANAPlayerCharacter>(CharacterClass, Location, Rotation, SpawnParams);
	if (NewCharacter == nullptr)
	{
		return;
	}

	Controller->Possess(NewCharacter);
}
