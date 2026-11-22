// Copyright OneBee Studios. All rights reserved.

#include "Core/NALobbyGameMode.h"

#include "Algo/RandomShuffle.h"
#include "Algo/StableSort.h"
#include "Character/ProfessorCharacter.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Core/NAGameState.h"
#include "Core/NANicknameRule.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/GameMapType.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"

ANALobbyGameMode::ANALobbyGameMode()
{
	bUseSeamlessTravel = true;
}

void ANALobbyGameMode::PostInitializeComponents()
{
	// GameEventManager 이벤트 바인딩
	BindGameEvents();

	Super::PostInitializeComponents();
}

void ANALobbyGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			LobbyCountdownDuration = GameSettingManager->GetLobbyCountdownDuration();
		}
	}

	// NAGameState 유효성 검증
	if (IsValid(NAGameState) == true)
	{
		// NAGameState 초기 설정
		NAGameState->SetGamePhase(EGamePhase::Lobby);
		NAGameState->SetLobbyCountdownEndServerTime(0.0);
	}

	// OnJoinInProgressAllowedChanged 이벤트 송출 - 입장 가능
	if (IsValid(GetGameEventManager()))
	{
		GetGameEventManager()->OnJoinInProgressAllowedChanged.Broadcast(true);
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

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();

	if (IsValid(NAGameState) == true && IsValid(GetGameInstance()) == true)
	{
		if (UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>())
		{
			// 최대 플레이어 수 반영
			NAGameState->SetMaxPlayerCount(GameSettingManager->GetMaxPlayerCount());

			// 게임 셋팅
			NAGameState->SetEditableData(GameSettingManager->GetEditableData());
		}
	}
}

FString ANALobbyGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
										const FString& Options, const FString& Portal)
{
	FString ErrorMessage = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);

	// Super에서 PlayerState 초기화가 끝난 뒤에 닉네임 적용
	ANAPlayerState* NAPlayerState = IsValid(NewPlayerController) ? NewPlayerController->GetPlayerState<ANAPlayerState>() : nullptr;
	if (!IsValid(NAPlayerState))
	{
		return ErrorMessage;
	}

	// 접속 URL에 닉네임이 없으면(구버전 클라이언트 등) 기존처럼 ClientInitialize의 Server RPC로 전달됨
	FString EncodedNickname = UGameplayStatics::ParseOption(Options, NANicknameRule::ConnectOptionKey);
	if (EncodedNickname.IsEmpty())
	{
		return ErrorMessage;
	}

	// 서버 권한이라 ServerSetPlayerNickname이 로컬 실행되고, 서버에서 Sanitize도 다시 적용됨
	NAPlayerState->SetPlayerNickname(FGenericPlatformHttp::UrlDecode(EncodedNickname));

	return ErrorMessage;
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
	if (IsValid(GameInstance) == true)
	{
		GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();

		if (IsValid(GameEventManager) == true)
		{
			return GameEventManager;
		}
	}

	// GameEventManager 초기화 실패
	return nullptr;
}

void ANALobbyGameMode::BindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnCurrentPlayerCountUpdated.AddUObject(this, &ThisClass::HandleCurrentPlayerCountUpdated);
	GameEventManager->OnReadyPlayerCountUpdated.AddUObject(this, &ThisClass::HandleReadyPlayerCountUpdated);
}

void ANALobbyGameMode::UnbindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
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
		return false;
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
	// OnJoinInProgressAllowedChanged 이벤트 송출 - 입장 불가
	GetGameEventManager()->OnJoinInProgressAllowedChanged.Broadcast(false);

	// 로비 카운드다운 종료 서버 시각 설정
	const double LobbyCountdownEndServerTime = NAGameState->GetServerWorldTimeSeconds() + LobbyCountdownDuration;
	NAGameState->SetLobbyCountdownEndServerTime(LobbyCountdownEndServerTime);

	// 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		LobbyCountdownTimerHandle,
		this,
		&ThisClass::HandleLobbyCountdownTimerExpired,
		LobbyCountdownDuration,
		false);
}

void ANALobbyGameMode::StopLobbyCountdown()
{
	// OnJoinInProgressAllowedChanged 이벤트 송출 - 입장 가능
	GetGameEventManager()->OnJoinInProgressAllowedChanged.Broadcast(true);

	// 카운트다운 진행 중인지 확인
	if (GetWorldTimerManager().IsTimerActive(LobbyCountdownTimerHandle) == false)
	{
		return;
	}

	// 타이머 초기화
	GetWorldTimerManager().ClearTimer(LobbyCountdownTimerHandle);

	// 카운트다운 시간 초기화
	NAGameState->SetLobbyCountdownEndServerTime(0.0);

	// 카운트다운 취소 알림
	NAGameState->SetLobbyCountdownEndServerTime(0.0);
}

void ANALobbyGameMode::HandleLobbyCountdownTimerExpired()
{
	// 게임 설정 매니저
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	// 방 만들기 메뉴에서 맵이 선택되지 않았으면 기본 맵으로 진행
	if (GameSettingManager->GetGameMapType() == EGameMapType::None)
	{
		GameSettingManager->SetGameMapType(EGameMapType::OpenCourtyard);
	}

	// TEMP: 임시 게임 설정
	/*GameSettingManager->SetPreparationDuration(10.f);
	GameSettingManager->SetPlayDuration(30.f);*/
	// ...

	// 설정된 게임 맵의 GameMapType
	EGameMapType GameMapType = GameSettingManager->GetGameMapType();

	// 로비에 있는 플레이어들에게 교수/학생의 역할을 랜덤하게 할당
	AssignRole();

	// 서버 맵 전환
	UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>();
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

	// 무작위로 섞은 뒤, 교수 캐릭터로 준비한 사람을 앞으로 (각 그룹 안의 순서는 무작위 그대로)
	// → 앞에서부터 교수 수만큼 교수: 교수 지원자가 많으면 그중 무작위, 모자라면 나머지(학생) 중 무작위로 채움
	Algo::RandomShuffle(Players);
	Algo::StableSortBy(Players, [](const ANAPlayerState* NAPS)
	{
		return Cast<AProfessorCharacter>(NAPS->GetPawn()) != nullptr ? 0 : 1;
	});

	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	const int32 TargetProfessorCount = FMath::Clamp(GameSettingManager->GetTargetProfessorCount(),
													1,                                 // 교수 최소 1명 보장
													FMath::Max(Players.Num() - 1, 0)); // 학생 최소 1명 보장

	// 역할 배정
	for (int32 i = 0; i < Players.Num(); ++i)
	{
		Players[i]->SetRoleType(i < TargetProfessorCount
									? ERoleType::Professor
									: ERoleType::Student);
	}
}

void ANALobbyGameMode::PrintPlayerCountLog()
{
	UE_LOG(LogTemp, Warning, TEXT("Ready Players: %d / %d"),
		   NAGameState->GetReadyPlayerCount(),
		   NAGameState->GetCurrentPlayerCount());
}
