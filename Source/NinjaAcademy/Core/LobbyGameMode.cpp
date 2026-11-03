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

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();

	// NAGameState 유효성 검증
	checkf(
		NAGameState,
		TEXT("NAGameState is invalid."));

	// NAGameState 초기 설정
	NAGameState->SetGamePhase(EGamePhase::Lobby);

	// GameEventManager 초기화
	GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();

	// GameEventManager 유효성 검증
	checkf(
		IsValid(GameEventManager),
		TEXT("GameEventManager is invalid."));
}

void ALobbyGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}
