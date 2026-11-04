// Copyright OneBee Studios. All rights reserved.

#include "Core/NAMainMenuGameMode.h"

#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"

ANAMainMenuGameMode::ANAMainMenuGameMode()
{
	bUseSeamlessTravel = true;

	GameStateClass = ANAGameState::StaticClass();
	PlayerStateClass = ANAPlayerState::StaticClass();
}

void ANAMainMenuGameMode::BeginPlay()
{
	Super::BeginPlay();
}

void ANAMainMenuGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ANAMainMenuGameMode::InitGameState()
{
	Super::InitGameState();

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();

	// NAGameState 유효성 검증
	checkf(
		IsValid(NAGameState),
		TEXT("NAGameState is invalid."));

	// NAGameState 초기 설정
	NAGameState->SetGamePhase(EGamePhase::MainMenu);
}
