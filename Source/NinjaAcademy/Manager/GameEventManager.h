// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/RoleType.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GameEventManager.generated.h"

enum class EGamePhase : uint8;
class ANAPlayerState;

/* NALobbyGameMode */

// 로비 카운트다운 시작 알림 델리게이트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnLobbyCountdownStarted,
	double // LobbyCountdownEndServerTime
);

// 로비 카운트다운 중단 알림 델리게이트
DECLARE_MULTICAST_DELEGATE(
	FOnLobbyCountdownStopped);

/* NAGameState */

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

// LobbyCountdownEndServerTime 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnLobbyCountdownEndServerTimeUpdated,
	double // NewLobbyCountdownEndServerTime
);

// PreparationTimeRemaining 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnPreparationTimeRemainingUpdated,
	float // NewPreparationTimeRemaining
);

// GameTimeRemaining 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnGameTimeRemainingUpdated,
	float // NewGameTimeRemaining
);

// 각 역할 수 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerRoleCountUpdated,
	ERoleType, // RoleType
	int32      // NewCount
);

// 남은 학생 수 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnRemainingStudentCountUpdated,
	float // NewGameTimeRemaining
);

// 모든 학생 제압 이벤트
DECLARE_MULTICAST_DELEGATE(
	FOnAllStudentsEliminated)

/* NAPlayerState */

// 플레이어 Nickname 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerNicknameUpdated,
	const ANAPlayerState*, // NAPlayerState
	const FString&         // NewNickname
);

// 플레이어 RoleType 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerRoleTypeUpdated,
	const ANAPlayerState*, // NAPlayerState
	ERoleType              // NewRoleType
);

// 플레이어 Ready 상태 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerReadyStateUpdated,
	const ANAPlayerState*, // NAPlayerState
	bool                   // NewReadyState
);

// 플레이어 Student Score 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerStudentScoreUpdated,
	const ANAPlayerState*, // NAPlayerState
	int32                  // NewStudentScore
);

// 플레이어 Disguising 상태 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerDisguisingStateUpdated,
	const ANAPlayerState*, // NAPlayerState
	bool                   // NewDisguisingState
);

// 플레이어 Alive 상태 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerAliveStateUpdated,
	const ANAPlayerState*, // NAPlayerState
	bool                   // NewAliveState
);

/* 멀티플레이 */

// 게임 진행 중 입장 가능 여부 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnJoinInProgressAllowedChanged,
	bool // bIsAllowed
);

UCLASS()
class NINJAACADEMY_API UGameEventManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/* NALobbyGameMode */
	FOnLobbyCountdownStarted OnLobbyCountdownStarted;
	FOnLobbyCountdownStopped OnLobbyCountdownStopped;

	/* NAGameState 변경 이벤트 */
	FOnGamePhaseUpdated OnGamePhaseUpdated;

	FOnMaxPlayerCountUpdated OnMaxPlayerCountUpdated;
	FOnCurrentPlayerCountUpdated OnCurrentPlayerCountUpdated;
	FOnReadyPlayerCountUpdated OnReadyPlayerCountUpdated;

	FOnLobbyCountdownEndServerTimeUpdated OnLobbyCountdownEndServerTimeUpdated;
	FOnPreparationTimeRemainingUpdated OnPreparationTimeRemainingUpdated;
	FOnGameTimeRemainingUpdated OnGameTimeRemainingUpdated;

	FOnPlayerRoleCountUpdated OnPlayerRoleCountUpdated;

	FOnRemainingStudentCountUpdated OnRemainingStudentCountUpdated;
	FOnAllStudentsEliminated OnAllStudentsEliminated;

	/* NAPlayerState 변경 이벤트 */
	FOnPlayerNicknameUpdated OnPlayerNicknameUpdated;
	FOnPlayerRoleTypeUpdated OnPlayerRoleTypeUpdated;
	FOnPlayerReadyStateUpdated OnPlayerReadyStateUpdated;

	FOnPlayerStudentScoreUpdated OnPlayerStudentScoreUpdated;
	FOnPlayerDisguisingStateUpdated OnPlayerDisguisingStateUpdated;
	FOnPlayerAliveStateUpdated OnPlayerAliveStateUpdated;

	/* 멀티플레이 이벤트 */
	FOnJoinInProgressAllowedChanged OnJoinInProgressAllowedChanged;
};
