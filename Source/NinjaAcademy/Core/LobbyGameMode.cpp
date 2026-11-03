// Copyright OneBee Studios. All rights reserved.

#include "Core/LobbyGameMode.h"

#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"
#include "Manager/GameEventManager.h"

ALobbyGameMode::ALobbyGameMode()
{
	bUseSeamlessTravel = true;

	GameStateClass = ANAGameState::StaticClass();
	PlayerStateClass = ANAPlayerState::StaticClass();
}

void ALobbyGameMode::BeginPlay()
{
	Super::BeginPlay();

	// GameEventManager 초기화
	GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();

	// GameEventManager 유효성 검증
	checkf(
		IsValid(GameEventManager),
		TEXT("GameEventManager is invalid."));

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnReadyPlayerCountUpdated.AddUObject(this, &ThisClass::HandleReadyPlayerCountUpdated);
}

void ALobbyGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager의 모든 이벤트 바인딩 해제
	GameEventManager->OnReadyPlayerCountUpdated.RemoveAll(this);

	Super::EndPlay(EndPlayReason);
}

void ALobbyGameMode::InitGameState()
{
	Super::InitGameState();

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();

	// NAGameState 유효성 검증
	checkf(
		IsValid(NAGameState),
		TEXT("NAGameState is invalid."));

	// NAGameState 초기 설정
	NAGameState->SetGamePhase(EGamePhase::Lobby);
	NAGameState->SetLobbyCountdownTimeRemaining(LobbyCoundownTime);
}

bool ALobbyGameMode::CanStartLobbyCountdown() const
{
	const int32 ReadyPlayerCount = NAGameState->GetReadyPlayerCount();
	const int32 CurrentPlayerCount = NAGameState->GetCurrentPlayerCount();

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

void ALobbyGameMode::CheckLobbyCountdownStart()
{
	// 로비 카운트다운 시작 조건 확인
	if (CanStartLobbyCountdown() == false)
	{
		// 카운트다운 종료
		StopLobbyCountdown();

		return;
	}

	// 이미 카운트다운이 진행 중인지 확인
	if (GetWorldTimerManager().IsTimerActive(LobbyCountdownTimerHandle) == true)
	{
		return;
	}

	// 로비 카운트다운 시작
	StartLobbyCountdown();
}

void ALobbyGameMode::StartLobbyCountdown()
{
	// OnLobbyCountdownStarted 이벤트 송출
	GameEventManager->OnLobbyCountdownStarted.Broadcast();

	// 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		LobbyCountdownTimerHandle,
		this,
		&ThisClass::UpdateLobbyCountdown,
		LobbyCountdownUpdateInterval,
		true);
}

void ALobbyGameMode::UpdateLobbyCountdown()
{
	const float LobbyCountdownTimeRemaining = NAGameState->GetLobbyCountdownTimeRemaining();

	// 카운트다운 종료
	if (LobbyCountdownTimeRemaining <= 0.f)
	{
		GetWorldTimerManager().ClearTimer(LobbyCountdownTimerHandle);

		TravelToGame();
	}

	NAGameState->SetLobbyCountdownTimeRemaining(LobbyCountdownTimeRemaining - LobbyCountdownUpdateInterval);
}

void ALobbyGameMode::StopLobbyCountdown()
{
	// 카운트다운 진행 중인지 확인
	if (GetWorldTimerManager().IsTimerActive(LobbyCountdownTimerHandle) == false)
	{
		return;
	}

	// 타이머 초기화
	GetWorldTimerManager().ClearTimer(LobbyCountdownTimerHandle);

	// 카운트다운 시간 초기화
	NAGameState->SetLobbyCountdownTimeRemaining(LobbyCoundownTime);

	// 카운트다운 종료 알림
	GameEventManager->OnLobbyCountdownStopped.Broadcast();
}

void ALobbyGameMode::TravelToGame()
{
	const FSoftObjectPath MapPath = GameMap.ToSoftObjectPath();

	GetWorld()->ServerTravel(MapPath.ToString());
}

void ALobbyGameMode::HandleReadyPlayerCountUpdated(int32 NewReadyPlayerCount)
{
	CheckLobbyCountdownStart();
}
