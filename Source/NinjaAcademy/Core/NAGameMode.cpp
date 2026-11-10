// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameMode.h"

#include "Algo/RandomShuffle.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/RoleType.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "Disguise/Spawn/DisguiseSpawnerBase.h"
#include "EngineUtils.h"

ANAGameMode::ANAGameMode()
{
	bUseSeamlessTravel = true;
}

UClass* ANAGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	if (const ANAPlayerState* NAPS = InController ? InController->GetPlayerState<ANAPlayerState>() : nullptr)
	{
		if (NAPS->GetRoleType() == ERoleType::Professor && ProfessorCharacterClass)
			return ProfessorCharacterClass;
		if (NAPS->GetRoleType() == ERoleType::Student && StudentCharacterClass)
			return StudentCharacterClass;
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

void ANAGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	if (ANAPlayerState* NAPS = NewPlayer->GetPlayerState<ANAPlayerState>())
	{
		// 로비에서 이미 정해졌다면 건드리지 않음
		if (NAPS->GetRoleType() == ERoleType::None)
		{
			bool bHasProfessor = false;
			for (APlayerState* Other : GameState->PlayerArray)
			{
				const ANAPlayerState* O = Cast<ANAPlayerState>(Other);
				if (O && O != NAPS && O->GetRoleType() == ERoleType::Professor)
				{
					bHasProfessor = true;
					break;
				}
			}
			NAPS->SetRoleType(bHasProfessor ? ERoleType::Student : ERoleType::Professor);
		}
	}

	Super::HandleStartingNewPlayer_Implementation(NewPlayer);
}

bool ANAGameMode::CanSpectate_Implementation(APlayerController* Viewer, APlayerState* ViewTarget)
{
	const ANAPlayerState* NAPS = Cast<ANAPlayerState>(ViewTarget);
	return NAPS && NAPS->IsAlive() && Viewer->PlayerState != ViewTarget;
}

void ANAGameMode::PostInitializeComponents()
{
	// GameEventManager 이벤트 바인딩
	BindGameEvents();

	Super::PostInitializeComponents();
}

void ANAGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Preparation 시작
	StartPreparation();

	// 변신가능 동물,물체 스폰시작
	StartSpawnDisguiseActors();
}

void ANAGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager 이벤트 바인딩 해제
	UnbindGameEvents();

	Super::EndPlay(EndPlayReason);
}

void ANAGameMode::InitGameState()
{
	Super::InitGameState();

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();
}

UGameEventManager* ANAGameMode::GetGameEventManager()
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

void ANAGameMode::BindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnAllStudentsEliminated.AddUObject(this, &ThisClass::HandleAllStudentsEliminated);
	GameEventManager->OnPlayerAliveStateUpdated.AddUObject(this, &ThisClass::HandlePlayerAliveStateUpdated);
}

void ANAGameMode::UnbindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩 해제
	GameEventManager->OnAllStudentsEliminated.RemoveAll(this);
	GameEventManager->OnPlayerAliveStateUpdated.RemoveAll(this);
}

void ANAGameMode::StartPreparation()
{
	UE_LOG(LogTemp, Warning, TEXT("Preparation Started"));

	// Preparation 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Preparation);

	// 역할 할당
	AssignPlayerRoles();

	// 게임 준비 종료 서버 시각 설정
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	const double PreparationEndServerTime = NAGameState->GetServerWorldTimeSeconds() + GameSettingManager->PreparationDuration;
	NAGameState->SetPreparationEndServerTime(PreparationEndServerTime);

	// Preparation 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		PreparationTimerHandle,
		this,
		&ThisClass::HandlePreparationTimerExpired,
		GameSettingManager->PreparationDuration,
		false);
}

void ANAGameMode::HandlePreparationTimerExpired()
{
	UE_LOG(LogTemp, Warning, TEXT("Preparation Finished"));

	GetWorldTimerManager().ClearTimer(PreparationTimerHandle);

	StartPlayPhase();
}

void ANAGameMode::AssignPlayerRoles()
{
	// 월드의 PlayerController 배열
	TArray<ANAPlayerController*> PlayerControllers;

	// PlayerControllers 초기화
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		ANAPlayerController* PlayerController = Cast<ANAPlayerController>(Iterator->Get());

		if (IsValid(PlayerController) == true)
		{
			PlayerControllers.Add(PlayerController);
		}
	}

	// 랜덤 셔플
	Algo::RandomShuffle(PlayerControllers);

	// 목표 교수 수
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	const int32 TargetProfessorCount = GameSettingManager->TargetProfessorCount;

	// 역할 할당
	for (int32 Index = 0; Index < PlayerControllers.Num(); ++Index)
	{
		ANAPlayerController* PlayerController = PlayerControllers[Index];

		// 교수 역할
		if (Index < TargetProfessorCount)
		{
			// TODO: 플레이어에 교수 역할 할당
			// ex) PlayerController->AssignPlayerRole(ERoleType::Professor)
		}
		// 학생 역할
		else
		{
			// TODO: 플레이어에 학생 역할 할당
			// ex) PlayerController->AssignPlayerRole(ERoleType::Student)
		}
	}
}

void ANAGameMode::StartPlayPhase()
{
	UE_LOG(LogTemp, Warning, TEXT("Game Started"));

	// Play 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Play);

	// 게임 플레이 종료 서버 시각 설정
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	const double PlayEndServerTime = NAGameState->GetServerWorldTimeSeconds() + GameSettingManager->PlayDuration;
	NAGameState->SetPlayEndServerTime(PlayEndServerTime);

	// Play 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		PlayTimerHandle,
		this,
		&ThisClass::HandlePlayTimerExpired,
		GameSettingManager->PlayDuration,
		false);
}

void ANAGameMode::HandlePlayTimerExpired()
{
	HandleGameFinished();
}

void ANAGameMode::HandleGameFinished()
{
	UE_LOG(LogTemp, Warning, TEXT("Game Finished"));

	GetWorldTimerManager().ClearTimer(PlayTimerHandle);

	// Finished 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Finished);

	// TODO: 모두 복귀 준비 완료 or 일정 시간 뒤 진행

	ReturnToLobby();
}

void ANAGameMode::ReturnToLobby()
{
	UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>();

	// 로비 맵 전환
	NAAdvancedFriendsGameInstance->TravelToLobby();
}

void ANAGameMode::SwitchSpectatorsWatching(const APlayerState* LostTarget)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ANAPlayerController* NAPC = Cast<ANAPlayerController>(It->Get());
		if (!NAPC || !NAPC->IsInState(NAME_Spectating))
		{
			continue;
		}
		else if (NAPC->GetSpectateTarget() != LostTarget) // 현재 관전중인 플레이어가 사망한 게 아니라면 버튼 활성화만 갱신
		{
			NAPC->JudgeCanSwitchViewTarget();
			continue;
		}

		NAPC->SwitchSpectateTarget(1); // 현재 관전중인 플레이어가 사망했다면 다음 플레이어 시점으로 넘어감
	}
}

void ANAGameMode::HandleAllStudentsEliminated()
{
	HandleGameFinished();
}

void ANAGameMode::StartSpawnDisguiseActors()
{
	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green, FString::Printf(TEXT("SpawnStart !")));
	for (TActorIterator<ADisguiseSpawnerBase> It(GetWorld()); It; ++It)
	{
		ADisguiseSpawnerBase* Spawner = *It;
		if (Spawner)
		{
			Spawner->StartSpawn();
		}
	}
}

void ANAGameMode::HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState)
{
	if (bNewAliveState == false)
	{
		SwitchSpectatorsWatching(NAPlayerState);
	}
}
