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

	// NAGameState 유효성 검증
	if (IsValid(NAGameState) == true)
	{
		// NAGameState 초기 설정
		NAGameState->SetGamePhase(EGamePhase::Preparation);
	}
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
