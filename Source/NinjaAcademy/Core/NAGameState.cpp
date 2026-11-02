// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameState.h"

#include "Manager/GameEventManager.h"
#include "Net/UnrealNetwork.h"

ANAGameState::ANAGameState()
{
	bReplicates = true;
}

void ANAGameState::BeginPlay()
{
	Super::BeginPlay();

	// GameEventManager 초기화
	GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();

	// GameEventManager 유효성 검증
	checkf(
		IsValid(GameEventManager),
		TEXT("GameEventManager is invalid."));

	// GameEventManager 이벤트 바인딩
}

void ANAGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager의 모든 이벤트 바인딩 해제

	Super::EndPlay(EndPlayReason);
}

void ANAGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, GamePhase);
}

void ANAGameState::OnRep_GamePhase()
{
	GameEventManager->OnGamePhaseUpdated.Broadcast(GamePhase);
}

void ANAGameState::SetGamePhase(EGamePhase NewGamePhase)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 GamePhase 변경 방지
	if (GamePhase == NewGamePhase)
	{
		return;
	}

	GamePhase = NewGamePhase;

	GameEventManager->OnGamePhaseUpdated.Broadcast(GamePhase);
}
