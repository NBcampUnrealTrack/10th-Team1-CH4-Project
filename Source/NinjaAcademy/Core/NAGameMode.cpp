// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameMode.h"

#include "Algo/RandomShuffle.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Data/Enum/RoleType.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"

ANAGameMode::ANAGameMode()
{
	bUseSeamlessTravel = true;
}

UClass* ANAGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	if (!InController) return Super::GetDefaultPawnClassForController_Implementation(InController);

	if (bProfessorAssigned)
	{
		return StudentCharacterClass;
	}
	bProfessorAssigned = true;
	return ProfessorCharacterClass;
}

void ANAGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Preparation 시작
	StartPreparation();
}

void ANAGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager 유효성 검증
	if (IsValid(GameEventManager) == true)
	{
		// GameEventManager 이벤트 바인딩 해제
		GameEventManager->OnAllStudentsEliminated.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ANAGameMode::InitGameState()
{
	Super::InitGameState();

	// GameInstance 초기화
	UGameInstance* GameInstance = GetGameInstance();

	// GameInstance 유효성 검증
	if (IsValid(GameInstance) == true)
	{
		// GameEventManager 초기화
		GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();

		// GameEventManager 유효성 검증
		if (IsValid(GameEventManager) == true)
		{
			// GameEventManager 이벤트 바인딩
			GameEventManager->OnAllStudentsEliminated.AddUObject(this, &ThisClass::HandleAllStudentsEliminated);
		}

		// GameSettingManager 초기화
		GameSettingManager = GameInstance->GetSubsystem<UGameSettingManager>();
	}

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();
}

void ANAGameMode::StartPreparation()
{
	UE_LOG(LogTemp, Warning, TEXT("Preparation Started"));

	// Preparation 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Preparation);

	// 역할 할당
	AssignPlayerRoles();

	// 준비 시간 설정
	NAGameState->SetPreparationTimeRemaining(PreparationTime);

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
	NAGameState->SetGameTimeRemaining(GameTime);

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
	const FSoftObjectPath MapPath = LobbyMap.ToSoftObjectPath().GetLongPackageName();

	GetWorld()->ServerTravel(MapPath.ToString());
}

void ANAGameMode::HandleAllStudentsEliminated()
{
	OnGameFinished();
}
