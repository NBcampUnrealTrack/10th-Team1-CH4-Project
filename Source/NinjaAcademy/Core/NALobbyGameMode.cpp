// Copyright OneBee Studios. All rights reserved.

#include "Core/NALobbyGameMode.h"

#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/GameMapType.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"

ANALobbyGameMode::ANALobbyGameMode()
{
	bUseSeamlessTravel = true;
}

void ANALobbyGameMode::BeginPlay()
{
	Super::BeginPlay();

	// NAGameState 유효성 검증
	if (IsValid(NAGameState) == true)
	{
		// NAGameState 초기 설정
		NAGameState->SetGamePhase(EGamePhase::Lobby);
		NAGameState->SetLobbyCountdownTimeRemaining(LobbyCoundownTime);
	}
}

void ANALobbyGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager 이벤트 바인딩 해제
	UnbindGameEvents();

	Super::EndPlay(EndPlayReason);
}

void ANALobbyGameMode::InitGameState()
{
	Super::InitGameState();

	// GameInstance 초기화
	UGameInstance* GameInstance = GetGameInstance();

	// GameInstance 유효성 검증
	if (IsValid(GameInstance) == true)
	{
		// GameSettingManager 초기화
		GameSettingManager = GameInstance->GetSubsystem<UGameSettingManager>();
	}

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();
}

UGameEventManager* ANALobbyGameMode::GetGameEventManager()
{
	// 기존에 캐싱된 GameEventManager 반환
	if (IsValid(GameEventManager) == true)
	{
		return GameEventManager;
	}

	// GameEventManager 초기화 시도
	UGameInstance* GameInstance = GetGameInstance();
	if (IsValid(GameInstance) == false)
	{
		GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();

		if (IsValid(GameEventManager) == true)
		{
			// 게임 이벤트 바인딩
			BindGameEvents();

			return GameEventManager;
		}
	}

	// GameEventManager 초기화 실패
	return nullptr;
}

void ANALobbyGameMode::BindGameEvents()
{
	// GameEventManager 유효성 검증
	if (IsValid(GameEventManager) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnCurrentPlayerCountUpdated.AddUObject(this, &ThisClass::HandleCurrentPlayerCountUpdated);
	GameEventManager->OnReadyPlayerCountUpdated.AddUObject(this, &ThisClass::HandleReadyPlayerCountUpdated);
}

void ANALobbyGameMode::UnbindGameEvents()
{
	// GameEventManager 유효성 검증
	if (IsValid(GameEventManager) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩 해제
	GameEventManager->OnCurrentPlayerCountUpdated.RemoveAll(this);
	GameEventManager->OnReadyPlayerCountUpdated.RemoveAll(this);
}

bool ANALobbyGameMode::CanStartLobbyCountdown() const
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
		// TEMP: 1인 테스트를 위해 임시 주석 처리
		// return false;
	}

	return true;
}

void ANALobbyGameMode::CheckLobbyCountdownStart()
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

void ANALobbyGameMode::StartLobbyCountdown()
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

void ANALobbyGameMode::UpdateLobbyCountdown()
{
	const float LobbyCountdownTimeRemaining = NAGameState->GetLobbyCountdownTimeRemaining();

	// 카운트다운 종료
	if (LobbyCountdownTimeRemaining <= 0.f)
	{
		GetWorldTimerManager().ClearTimer(LobbyCountdownTimerHandle);

		OnLobbyCountdownCompleted();
	}

	NAGameState->SetLobbyCountdownTimeRemaining(LobbyCountdownTimeRemaining - LobbyCountdownUpdateInterval);

	UE_LOG(LogTemp, Warning, TEXT("Lobby Countdown: %.1f"),
		   NAGameState->GetLobbyCountdownTimeRemaining());
}

void ANALobbyGameMode::StopLobbyCountdown()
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

void ANALobbyGameMode::OnLobbyCountdownCompleted()
{
	UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>();

	// TEMP: 임시 게임 설정
	GameSettingManager->GameMapType = EGameMapType::Default;
	GameSettingManager->TargetProfessorCount = 1;
	GameSettingManager->PreparationDuration = 10.f;
	GameSettingManager->GameDuration = 30.f;

	// 설정된 게임 맵의 MapId
	EGameMapType GameMapType = GameSettingManager->GameMapType;

	// 로비에 있는 플레이어들에게 교수/학생의 역할을 랜덤하게 할당
	AssignRole();

	// 서버 맵 전환
	NAAdvancedFriendsGameInstance->TravelToGame(GameMapType);
}

void ANALobbyGameMode::HandleCurrentPlayerCountUpdated(int32 NewCurrentPlayerCount)
{
	PrintPlayerCountLog();

	CheckLobbyCountdownStart();
}

void ANALobbyGameMode::HandleReadyPlayerCountUpdated(int32 NewReadyPlayerCount)
{
	PrintPlayerCountLog();

	CheckLobbyCountdownStart();
}

void ANALobbyGameMode::AssignRole()
{
	TArray<ANAPlayerState*> Players;
	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (ANAPlayerState* NAPS = Cast<ANAPlayerState>(PS))
		{
			if (!NAPS->IsSpectator())
			{
				Players.Add(NAPS);
			}
		}
	}
	if (Players.IsEmpty())
	{
		return;
	}

	const int32 ProfessorIdx = FMath::RandRange(0, Players.Num() - 1);
	for (int32 i = 0; i < Players.Num(); ++i)
	{
		Players[i]->SetRoleType(i == ProfessorIdx ? ERoleType::Professor : ERoleType::Student);
	}
}

void ANALobbyGameMode::PrintPlayerCountLog()
{
	UE_LOG(LogTemp, Warning, TEXT("Ready Players: %d / %d"),
		   NAGameState->GetReadyPlayerCount(),
		   NAGameState->GetCurrentPlayerCount());
}
