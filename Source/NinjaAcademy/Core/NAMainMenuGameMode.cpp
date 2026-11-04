// Copyright OneBee Studios. All rights reserved.

#include "Core/NAMainMenuGameMode.h"

#include "Core/NAGameState.h"

ANAMainMenuGameMode::ANAMainMenuGameMode()
{
	bUseSeamlessTravel = true;
}

void ANAMainMenuGameMode::BeginPlay()
{
	Super::BeginPlay();

	// NAGameState 유효성 검증
	if (IsValid(NAGameState) == true)
	{
		// NAGameState 초기 설정
		NAGameState->SetGamePhase(EGamePhase::MainMenu);
	}
}

void ANAMainMenuGameMode::InitGameState()
{
	Super::InitGameState();

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();
}
