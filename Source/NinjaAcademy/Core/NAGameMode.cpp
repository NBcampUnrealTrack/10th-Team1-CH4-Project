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

	// 준비 시간 설정
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	NAGameState->SetPreparationTimeRemaining(GameSettingManager->PreparationDuration);

	// Preparation 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		PreparationTimeTimerHandle,
		this,
		&ThisClass::UpdatePreparationTime,
		PreparationTimeUpdateInterval,
		true);
}

void ANAGameMode::UpdatePreparationTime()
{
	const float PreparationTimeRemaining = NAGameState->GetPreparationTimeRemaining();

	// Preparation 단계 종료
	if (PreparationTimeRemaining <= 0.f)
	{
		OnPreparationFinished();
	}

	NAGameState->SetPreparationTimeRemaining(PreparationTimeRemaining - PreparationTimeUpdateInterval);
}

void ANAGameMode::OnPreparationFinished()
{
	UE_LOG(LogTemp, Warning, TEXT("Preparation Finished"));

	GetWorldTimerManager().ClearTimer(PreparationTimeTimerHandle);

	StartGame();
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

void ANAGameMode::StartGame()
{
	UE_LOG(LogTemp, Warning, TEXT("Game Started"));

	// InProgress 단계 설정
	NAGameState->SetGamePhase(EGamePhase::InProgress);

	// 게임 시간 설정
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	NAGameState->SetGameTimeRemaining(GameSettingManager->GameDuration);

	// InProgress 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		GameTimeTimerHandle,
		this,
		&ThisClass::UpdateGameTime,
		GameTimeUpdateInterval,
		true);
}

void ANAGameMode::UpdateGameTime()
{
	const float GameTimeRemaining = NAGameState->GetGameTimeRemaining();

	// Preparation 단계 종료
	if (GameTimeRemaining <= 0.f)
	{
		OnGameFinished();
	}

	NAGameState->SetGameTimeRemaining(GameTimeRemaining - GameTimeUpdateInterval);
}

void ANAGameMode::OnGameFinished()
{
	UE_LOG(LogTemp, Warning, TEXT("Game Finished"));

	GetWorldTimerManager().ClearTimer(GameTimeTimerHandle);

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
		if (!NAPC || !NAPC->IsInState(NAME_Spectating) || NAPC->GetSpectateTarget() != LostTarget)
		{
			continue;
		}

		NAPC->SwitchSpectateTarget(1);
	}
}

void ANAGameMode::HandleAllStudentsEliminated()
{
	OnGameFinished();
}

void ANAGameMode::HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState)
{
	if (bNewAliveState == false)
	{
		SwitchSpectatorsWatching(NAPlayerState);
	}
}
