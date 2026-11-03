// Copyright OneBee Studios. All rights reserved.

#include "Actor/ReadyZone.h"

#include "Components/BoxComponent.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/GamePhase.h"
#include "GameFramework/PlayerState.h"
#include "Manager/GameEventManager.h"

TMap<int32, int32> AReadyZone::OverlappingCountMap = {};

AReadyZone::AReadyZone()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision Box"));
	SetRootComponent(CollisionBox);

	// Pawn 채널 Overlap 활성화
	CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionBox->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 오버랩 이벤트 활성화
	CollisionBox->SetGenerateOverlapEvents(true);

	// 오버랩 이벤트 바인딩
	CollisionBox->OnComponentBeginOverlap.AddDynamic(
		this, &ThisClass::HandleBeginOverlap);

	CollisionBox->OnComponentEndOverlap.AddDynamic(
		this, &ThisClass::HandleEndOverlap);
}

void AReadyZone::BeginPlay()
{
	Super::BeginPlay();

	// GameEventManager 초기화
	GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();

	// GameEventManager 유효성 검증
	checkf(
		IsValid(GameEventManager),
		TEXT("GameEventManager is invalid."));

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnGamePhaseUpdated.AddUObject(this, &ThisClass::HandleGamePhaseUpdated);
}

void AReadyZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 오버랩 이벤트 바인딩 해제
	CollisionBox->OnComponentBeginOverlap.RemoveAll(this);
	CollisionBox->OnComponentEndOverlap.RemoveAll(this);

	// GameEventManager 이벤트 바인딩 해제
	GameEventManager->OnGamePhaseUpdated.RemoveAll(this);

	Super::EndPlay(EndPlayReason);
}

void AReadyZone::HandleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	APawn* Pawn = Cast<APawn>(OtherActor);

	if (IsValid(Pawn) == false)
	{
		return;
	}

	ANAPlayerState* NAPS = Pawn->GetPlayerState<ANAPlayerState>();

	if (IsValid(NAPS) == false)
	{
		return;
	}

	// 플레이어 ID
	const int32 PlayerId = NAPS->GetPlayerId();

	// OverlappingCountMap 횟수 증가
	if (OverlappingCountMap.Contains(PlayerId) == false)
	{
		OverlappingCountMap.Add(PlayerId, 0);
	}

	// 준비 활성화
	if (OverlappingCountMap[PlayerId] == 0)
	{
		GameEventManager->OnPlayerReadyStateUpdated.Broadcast(NAPS, true);
	}

	OverlappingCountMap[PlayerId]++;
}

void AReadyZone::HandleEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	APawn* Pawn = Cast<APawn>(OtherActor);

	if (IsValid(Pawn) == false)
	{
		return;
	}

	ANAPlayerState* NAPS = Pawn->GetPlayerState<ANAPlayerState>();

	if (IsValid(NAPS) == false)
	{
		return;
	}

	// 플레이어 ID
	const int32 PlayerId = NAPS->GetPlayerId();

	// OverlappingCountMap 횟수 감소
	if (OverlappingCountMap.Contains(PlayerId) == true)
	{
		OverlappingCountMap[PlayerId]--;
	}

	// 준비 비활성화
	if (OverlappingCountMap[PlayerId] == 0)
	{
		GameEventManager->OnPlayerReadyStateUpdated.Broadcast(NAPS, false);
	}
}

void AReadyZone::HandleGamePhaseUpdated(EGamePhase NewGamePhase)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	if (NewGamePhase == EGamePhase::Lobby)
	{
		OverlappingCountMap.Empty();
	}
}
