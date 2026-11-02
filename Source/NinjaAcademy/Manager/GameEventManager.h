// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/GameInstanceSubsystem.h"

#include "GameEventManager.generated.h"

enum class EGamePhase : uint8;

// GamePhase 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnGamePhaseUpdated,
	EGamePhase // NewGamePhase
);

UCLASS()
class NINJAACADEMY_API UGameEventManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/* NAGameState 변경 이벤트 */
	FOnGamePhaseUpdated OnGamePhaseUpdated;
};
