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

// MaxPlayerCount 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnMaxPlayerCountUpdated,
	int32 // NewMaxPlayerCount
);

// CurrentPlayerCount 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnCurrentPlayerCountUpdated,
	int32 // NewCurrentPlayerCount
);

// ReadyPlayerCount 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnReadyPlayerCountUpdated,
	int32 // NewReadyPlayerCount
);

// LobbyCountdownTimeRemaining 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnLobbyCountdownTimeRemainingUpdated,
	float // NewLobbyCountdownTimeRemaining
);

UCLASS()
class NINJAACADEMY_API UGameEventManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/* NAGameState 변경 이벤트 */
	FOnGamePhaseUpdated OnGamePhaseUpdated;
	FOnMaxPlayerCountUpdated OnMaxPlayerCountUpdated;
	FOnCurrentPlayerCountUpdated OnCurrentPlayerCountUpdated;
	FOnReadyPlayerCountUpdated OnReadyPlayerCountUpdated;
	FOnLobbyCountdownTimeRemainingUpdated OnLobbyCountdownTimeRemainingUpdated;
};
