// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameMode.h"

#include "Core/NAGameState.h"
#include "Manager/GameEventManager.h"

ANAGameMode::ANAGameMode()
{
	bUseSeamlessTravel = true;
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
		}
	}

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();
}

void ANAGameMode::StartPreparation()
{
	UE_LOG(LogTemp, Warning, TEXT("Preparation Started"));

	// Preparation 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Preparation);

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

	// TODO
}
