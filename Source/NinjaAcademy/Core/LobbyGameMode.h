// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/GameModeBase.h"

#include "LobbyGameMode.generated.h"

class UGameEventManager;
class ANAGameState;

UCLASS()
class NINJAACADEMY_API ALobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

protected:
	// GameEventManager
	TObjectPtr<class UGameEventManager> GameEventManager;

	// NAGameState
	TObjectPtr<ANAGameState> NAGameState;

public:
	ALobbyGameMode();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
