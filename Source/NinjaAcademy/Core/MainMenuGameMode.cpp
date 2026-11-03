// Copyright OneBee Studios. All rights reserved.

#include "Core/MainMenuGameMode.h"

#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"

AMainMenuGameMode::AMainMenuGameMode()
{
	bUseSeamlessTravel = true;

	GameStateClass = ANAGameState::StaticClass();
	PlayerStateClass = ANAPlayerState::StaticClass();
}

void AMainMenuGameMode::BeginPlay()
{
	Super::BeginPlay();

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();

	// NAGameState 유효성 검증
	checkf(
		NAGameState,
		TEXT("NAGameState is invalid."));

	// NAGameState 초기 설정
	NAGameState->SetGamePhase(EGamePhase::MainMenu);
}

void AMainMenuGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}
