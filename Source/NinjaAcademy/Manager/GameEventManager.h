// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/RoleType.h"
#include "Data/Struct/NAEditableData.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GameEventManager.generated.h"

class UNASaveGame;
enum class EGamePhase : uint8;
enum class EGameEndReason : uint8;
enum class EGameResult : uint8;
class ANAPlayerState;

/* Game */

// SaveGame 로드 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnSaveGameLoaded,
	const UNASaveGame* // SaveGame
);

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

// PreparationEndServerTime 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnPreparationEndServerTimeUpdated,
	double // NewPreparationEndServerTime
);

// PlayEndServerTime 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnPlayEndServerTimeUpdated,
	double // NewGameEndServerTime
);

// ReturnToLobbyServerTime 변경 이벤트 (로비로 복귀하는 서버 시각)
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnReturnToLobbyServerTimeUpdated,
	double // NewReturnToLobbyServerTime
);

// 각 역할 수 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerRoleCountUpdated,
	ERoleType, // RoleType
	int32      // NewCount
);

// 살아있는 학생 수 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnAliveStudentCountUpdated,
	int32 // NewAliveStudentCount
);

// 합격 최소 점수 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnMinPassScoreUpdated,
	int32 // NewMinPassScore
);

// 게임 종료 요청 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnGameEndRequested,
	EGameEndReason // GameEndReason
);

// 교수의 백안 사용 이벤트 (서버가 승인한 백안, 모든 머신에서 발생)
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnByakuganUsed,
	const ANAPlayerState* // ProfessorPlayerState (백안을 쓴 교수)
);

// 결과 화면 UI 표시 요청 이벤트
DECLARE_MULTICAST_DELEGATE(FOnResultScreenRequested);

/* NAPlayerState */

// PlayerState 준비 완료 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnPlayerStateReady,
	const ANAPlayerState* // NAPlayerState
);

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
	int32 StudentScore     // NewStudentScore
);

// 플레이어 변신 대상별 점수 변경 이벤트 (서버와 해당 학생의 클라이언트에서만 발생)
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnPlayerDisguisePointsUpdated,
	const ANAPlayerState* // NAPlayerState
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
	bool bIsAlive          // NewAliveState
);

// 플레이어 Professor Score 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerProfessorScoreUpdated,
	const ANAPlayerState*, // NAPlayerState
	int32 ProfessorScore   // NewProfessorScore
);

// 플레이어의 게임 결과 GameResult 변경 이벤트
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerGameResultUpdated,
	const ANAPlayerState*, // NAPlayerState
	EGameResult            // GameResult
);

/* 멀티플레이 */

// 게임 진행 중 입장 가능 여부 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnJoinInProgressAllowedChanged,
	bool // bIsAllowed
);

// 게임 셋팅 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnEditableDataUpdated,
	const FNAEditableData&);

UCLASS()
class NINJAACADEMY_API UGameEventManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/* Game 관련 이벤트 */
	FOnSaveGameLoaded OnSaveGameLoaded;

	/* NAGameState 변경 이벤트 */
	FOnGamePhaseUpdated OnGamePhaseUpdated;

	FOnMaxPlayerCountUpdated OnMaxPlayerCountUpdated;
	FOnCurrentPlayerCountUpdated OnCurrentPlayerCountUpdated;
	FOnReadyPlayerCountUpdated OnReadyPlayerCountUpdated;

	FOnLobbyCountdownEndServerTimeUpdated OnLobbyCountdownEndServerTimeUpdated;
	FOnPreparationEndServerTimeUpdated OnPreparationEndServerTimeUpdated;
	FOnPlayEndServerTimeUpdated OnPlayEndServerTimeUpdated;
	FOnReturnToLobbyServerTimeUpdated OnReturnToLobbyServerTimeUpdated;

	FOnPlayerRoleCountUpdated OnPlayerRoleCountUpdated;
	FOnAliveStudentCountUpdated OnAliveStudentCountUpdated;

	FOnMinPassScoreUpdated OnMinPassScoreUpdated;

	FOnGameEndRequested OnGameEndRequested;

	FOnByakuganUsed OnByakuganUsed;
	FOnResultScreenRequested OnResultScreenRequested;

	/* NAPlayerState 변경 이벤트 */
	FOnPlayerStateReady OnPlayerStateReady;

	FOnPlayerNicknameUpdated OnPlayerNicknameUpdated;
	FOnPlayerRoleTypeUpdated OnPlayerRoleTypeUpdated;
	FOnPlayerReadyStateUpdated OnPlayerReadyStateUpdated;

	FOnPlayerStudentScoreUpdated OnPlayerStudentScoreUpdated;
	FOnPlayerDisguisePointsUpdated OnPlayerDisguisePointsUpdated;
	FOnPlayerDisguisingStateUpdated OnPlayerDisguisingStateUpdated;
	FOnPlayerAliveStateUpdated OnPlayerAliveStateUpdated;

	FOnPlayerProfessorScoreUpdated OnPlayerProfessorScoreUpdated;

	FOnPlayerGameResultUpdated OnPlayerGameResultUpdated;

	/* 멀티플레이 이벤트 */
	FOnJoinInProgressAllowedChanged OnJoinInProgressAllowedChanged;

	// 게임 셋팅 변경 이벤트
	FOnEditableDataUpdated OnEditableDataUpdated;
};
