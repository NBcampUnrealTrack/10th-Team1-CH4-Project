// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameState.h"

#include "Core/NAPlayerState.h"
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
	GameEventManager->OnPlayerReadyStateUpdated.AddUObject(this, &ThisClass::HandlePlayerReadyStateUpdated);
	GameEventManager->OnReadyPlayerCountUpdated.AddUObject(this, &ThisClass::HandleReadyPlayerCountUpdated);
}

void ANAGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager의 모든 이벤트 바인딩 해제
	GameEventManager->OnPlayerReadyStateUpdated.RemoveAll(this);
	GameEventManager->OnReadyPlayerCountUpdated.RemoveAll(this);

	Super::EndPlay(EndPlayReason);
}

void ANAGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, GamePhase);
	DOREPLIFETIME(ThisClass, MaxPlayerCount);
	DOREPLIFETIME(ThisClass, CurrentPlayerCount);
	DOREPLIFETIME(ThisClass, ReadyPlayerCount);
	DOREPLIFETIME(ThisClass, LobbyCountdownTimeRemaining);
	DOREPLIFETIME(ThisClass, PreparationTimeRemaining);
	DOREPLIFETIME(ThisClass, GameTimeRemaining);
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

	// 동일한 값 변경 방지
	if (GamePhase == NewGamePhase)
	{
		return;
	}

	GamePhase = NewGamePhase;

	GameEventManager->OnGamePhaseUpdated.Broadcast(GamePhase);
}

void ANAGameState::OnRep_MaxPlayerCount()
{
	GameEventManager->OnMaxPlayerCountUpdated.Broadcast(MaxPlayerCount);
}

void ANAGameState::SetMaxPlayerCount(int32 NewMaxPlayerCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (MaxPlayerCount == NewMaxPlayerCount)
	{
		return;
	}

	MaxPlayerCount = FMath::Max(0, NewMaxPlayerCount);

	GameEventManager->OnMaxPlayerCountUpdated.Broadcast(MaxPlayerCount);
}

void ANAGameState::OnRep_CurrentPlayerCount()
{
	GameEventManager->OnCurrentPlayerCountUpdated.Broadcast(CurrentPlayerCount);
}

void ANAGameState::SetCurrentPlayerCount(int32 NewCurrentPlayerCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (CurrentPlayerCount == NewCurrentPlayerCount)
	{
		return;
	}

	CurrentPlayerCount = FMath::Max(0, NewCurrentPlayerCount);

	GameEventManager->OnCurrentPlayerCountUpdated.Broadcast(CurrentPlayerCount);
}

void ANAGameState::OnRep_ReadyPlayerCount()
{
	GameEventManager->OnReadyPlayerCountUpdated.Broadcast(ReadyPlayerCount);
}

void ANAGameState::SetReadyPlayerCount(int32 NewReadyPlayerCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (ReadyPlayerCount == NewReadyPlayerCount)
	{
		return;
	}

	ReadyPlayerCount = FMath::Max(0, NewReadyPlayerCount);

	GameEventManager->OnReadyPlayerCountUpdated.Broadcast(ReadyPlayerCount);
}

void ANAGameState::HandlePlayerReadyStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewReadyState)
{
	// NAPlayerState 유효성 검증
	if (IsValid(NAPlayerState) == false)
	{
		return;
	}

	// 현재 GamePhase 확인 - Lobby일 때만 준비 상태 변경 가능
	if (GamePhase != EGamePhase::Lobby)
	{
		return;
	}

	const int32 NewReadyPlayerCount = ReadyPlayerCount + (bNewReadyState ? 1 : -1);

	SetReadyPlayerCount(NewReadyPlayerCount);
}

bool ANAGameState::CanStartLobbyCountdown() const
{
	// 모든 플레이어 준비 여부 확인
	if (ReadyPlayerCount < CurrentPlayerCount)
	{
		return false;
	}

	// 게임 플레이어 필요한 최소 인원 확인
	if (CurrentPlayerCount <= 1)
	{
		return false;
	}

	return true;
}

void ANAGameState::CheckLobbyCountdownStart()
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 로비 카운트다운 시작 조건 확인
	if (CanStartLobbyCountdown() == false)
	{
		return;
	}

	// TODO
}

void ANAGameState::HandleReadyPlayerCountUpdated(int32 NewReadyPlayerCount)
{
	CheckLobbyCountdownStart();
}

void ANAGameState::OnRep_LobbyCountdownTimeRemaining()
{
	GameEventManager->OnLobbyCountdownTimeRemainingUpdated.Broadcast(LobbyCountdownTimeRemaining);
}

void ANAGameState::SetLobbyCountdownTimeRemaining(int32 NewLobbyCountdownTimeRemaining)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (LobbyCountdownTimeRemaining == NewLobbyCountdownTimeRemaining)
	{
		return;
	}

	LobbyCountdownTimeRemaining = FMath::Max(0.f, NewLobbyCountdownTimeRemaining);

	GameEventManager->OnLobbyCountdownTimeRemainingUpdated.Broadcast(LobbyCountdownTimeRemaining);
}

void ANAGameState::OnRep_PreparationTimeRemaining()
{
	GameEventManager->OnPreparationTimeRemainingUpdated.Broadcast(PreparationTimeRemaining);
}

void ANAGameState::SetPreparationTimeRemaining(int32 NewPreparationTimeRemaining)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (PreparationTimeRemaining == NewPreparationTimeRemaining)
	{
		return;
	}

	PreparationTimeRemaining = FMath::Max(0.f, NewPreparationTimeRemaining);

	GameEventManager->OnPreparationTimeRemainingUpdated.Broadcast(PreparationTimeRemaining);
}

void ANAGameState::OnRep_GameTimeRemaining()
{
	GameEventManager->OnGameTimeRemainingUpdated.Broadcast(GameTimeRemaining);
}

void ANAGameState::SetGameTimeRemaining(int32 NewGameTimeRemaining)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (GameTimeRemaining == NewGameTimeRemaining)
	{
		return;
	}

	GameTimeRemaining = FMath::Max(0.f, NewGameTimeRemaining);

	GameEventManager->OnGameTimeRemainingUpdated.Broadcast(GameTimeRemaining);
}
