// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/GameModeBase.h"

#include "NAMainMenuGameMode.generated.h"

class ANAGameState;

UCLASS()
class NINJAACADEMY_API ANAMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

protected:
	// NAGameState
	UPROPERTY()
	TObjectPtr<ANAGameState> NAGameState;

public:
	ANAMainMenuGameMode();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void InitGameState() override;
};
