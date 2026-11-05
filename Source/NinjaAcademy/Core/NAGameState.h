// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GamePhase.h"
#include "GameFramework/GameStateBase.h"

#include "NAGameState.generated.h"

class UGameEventManager;

UCLASS()
class NINJAACADEMY_API ANAGameState : public AGameStateBase
{
	GENERATED_BODY()

protected:
	// GameEventManager
	UPROPERTY()
	TObjectPtr<UGameEventManager> GameEventManager;

public:
	ANAGameState();

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	/* Game Phase */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_GamePhase)
	EGamePhase GamePhase = EGamePhase::None;

	UFUNCTION()
	void OnRep_GamePhase();

public:
	FORCEINLINE EGamePhase GetGamePhase() const { return GamePhase; }

	void SetGamePhase(EGamePhase NewGamePhase);

	/* Players */
protected:
	// PlayerId를 key로 하여 플레이어를 관리하는 Map
	// 추가/제거는 AddPlayerState/RemovePlayerState에서만 수행함
	TMap<int32, ANAPlayerState*> PlayerStateMap;

	/* Lobby - Max Player Count */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_MaxPlayerCount)
	int32 MaxPlayerCount = 0;

	UFUNCTION()
	void OnRep_MaxPlayerCount();

public:
	FORCEINLINE int32 GetMaxPlayerCount() const { return MaxPlayerCount; }

	void SetMaxPlayerCount(int32 NewMaxPlayerCount);

	/* Lobby - Current Player Count */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_CurrentPlayerCount)
	int32 CurrentPlayerCount = 0;

	UFUNCTION()
	void OnRep_CurrentPlayerCount();

public:
	FORCEINLINE int32 GetCurrentPlayerCount() const { return CurrentPlayerCount; }

	void SetCurrentPlayerCount(int32 NewCurrentPlayerCount);

	/* Lobby - Ready Player Count */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_ReadyPlayerCount)
	int32 ReadyPlayerCount = 0;

	UFUNCTION()
	void OnRep_ReadyPlayerCount();

public:
	FORCEINLINE int32 GetReadyPlayerCount() const { return ReadyPlayerCount; }

	void SetReadyPlayerCount(int32 NewReadyPlayerCount);

protected:
	// Event Handler
	UFUNCTION()
	void HandlePlayerReadyStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewReadyState);

	/* Lobby - Countdown */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_LobbyCountdownTimeRemaining)
	float LobbyCountdownTimeRemaining = 0.f;

	UFUNCTION()
	void OnRep_LobbyCountdownTimeRemaining();

public:
	FORCEINLINE float GetLobbyCountdownTimeRemaining() const { return LobbyCountdownTimeRemaining; }

	void SetLobbyCountdownTimeRemaining(float NewLobbyCountdownTimeRemaining);

	/* Preparation - Timer */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_PreparationTimeRemaining)
	float PreparationTimeRemaining = 0.f;

	UFUNCTION()
	void OnRep_PreparationTimeRemaining();

public:
	FORCEINLINE float GetPreparationTimeRemaining() const { return PreparationTimeRemaining; }

	void SetPreparationTimeRemaining(float NewPreparationTimeRemaining);

	/* InProgress - Timer */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_GameTimeRemaining)
	float GameTimeRemaining = 0.f;

	UFUNCTION()
	void OnRep_GameTimeRemaining();

public:
	FORCEINLINE float GetGameTimeRemaining() const { return GameTimeRemaining; }

	void SetGameTimeRemaining(float NewGameTimeRemaining);

	/* Preparation & InProgress - Player Role */

	// Player Role Map - PlayerId를 key로 가지는 플레이어 별 RoleType 관리 Map
	UPROPERTY()
	TMap<int32, ERoleType> PlayerRoleMap;

	// Professor Count
protected:
	UPROPERTY(ReplicatedUsing = OnRep_ProfessorCount)
	int32 ProfessorCount = 0;

	UFUNCTION()
	void OnRep_ProfessorCount();

public:
	FORCEINLINE int32 GetProfessorCount() const { return ProfessorCount; }

	void SetProfessorCount(int32 NewProfessorCount);

	// Student Count
protected:
	UPROPERTY(ReplicatedUsing = OnRep_StudentCount)
	int32 StudentCount = 0;

	UFUNCTION()
	void OnRep_StudentCount();

public:
	FORCEINLINE int32 GetStudentCount() const { return StudentCount; }

	void SetStudentCount(int32 NewStudentCount);

	// Event Handler
protected:
	UFUNCTION()
	void HandlePlayerRoleTypeUpdated(const ANAPlayerState* NAPlayerState, ERoleType NewPlayerRole);

	/* InProgress - Remaining Student Count */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_RemainingStudentCount)
	int32 RemainingStudentCount = 0;

	UFUNCTION()
	void OnRep_RemainingStudentCount();

public:
	FORCEINLINE int32 GetRemainingStudentCount() const { return RemainingStudentCount; }

	void SetRemainingStudentCount(int32 NewRemainingStudentCount);

	// Event Handlers
protected:
	UFUNCTION()
	void HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState);
};
