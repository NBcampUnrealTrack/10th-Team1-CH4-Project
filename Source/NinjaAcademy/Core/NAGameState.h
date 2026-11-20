// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GameEndReason.h"
#include "Data/Enum/GamePhase.h"
#include "Data/Struct/NAEditableData.h"
#include "GameFramework/GameStateBase.h"

#include "NAGameState.generated.h"

class ANAPlayerState;
class UAudioComponent;
class UGameEventManager;
class USoundBase;
enum class EGameResult : uint8;
enum class ESkillType : uint8;

UCLASS()
class NINJAACADEMY_API ANAGameState : public AGameStateBase
{
	GENERATED_BODY()

	/* Constructor */
public:
	ANAGameState();

	/* AActor Interface */
protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	/* GameEventManager */
private:
	UPROPERTY()
	TObjectPtr<UGameEventManager> GameEventManager;

protected:
	// GameEventManager 반환 - 지연 초기화 (Lazy Initialization) 방식
	UGameEventManager* GetGameEventManager();

	// 게임 이벤트 바인딩
	void BindGameEvents();

	// 게임 이벤트 바인딩 해제
	void UnbindGameEvents();

	/* Game Phase */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_GamePhase)
	EGamePhase GamePhase = EGamePhase::None;

	UFUNCTION()
	void OnRep_GamePhase();

public:
	FORCEINLINE EGamePhase GetGamePhase() const { return GamePhase; }

	// 학생 스킬(변신, 손 인 등)을 쓸 수 있는 단계(로비, 준비, 플레이)인지 여부. 로비에서는 연습용으로 쓸 수 있다.
	// 스킬마다 쓸 수 있는 단계가 다르므로, 특정 스킬은 IsSkillUsablePhase(ESkillType)로 판정한다.
	FORCEINLINE bool IsSkillUsablePhase() const { return GamePhase == EGamePhase::Lobby || GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play; }

	// 이 스킬을 지금 단계에서 쓸 수 있는지 여부
	// - 교수 스킬(공격, 백안): 로비, 플레이. 준비 단계는 학생이 숨는 시간이라 쓸 수 없다.
	// - 그 밖의 스킬: IsSkillUsablePhase()와 같다.
	bool IsSkillUsablePhase(ESkillType Skill) const;

	void SetGamePhase(EGamePhase NewGamePhase);

	/* BGM */
protected:
	// 단계별 BGM. BP_NAGameState에서 지정한다. (비워 두면 그 단계는 BGM 없음)
	UPROPERTY(EditDefaultsOnly, Category = "BGM")
	TObjectPtr<USoundBase> MainMenuBGM;

	UPROPERTY(EditDefaultsOnly, Category = "BGM")
	TObjectPtr<USoundBase> LobbyBGM;

	// 준비 → 플레이까지 끊기지 않고 이어서 재생
	UPROPERTY(EditDefaultsOnly, Category = "BGM")
	TObjectPtr<USoundBase> PlayBGM;

	// 플레이 남은 시간이 HurryBGMRemainingTime 이하일 때 재생 (비워 두면 PlayBGM 유지)
	UPROPERTY(EditDefaultsOnly, Category = "BGM")
	TObjectPtr<USoundBase> HurryBGM;

	UPROPERTY(EditDefaultsOnly, Category = "BGM", meta = (ClampMin = "0.0"))
	float HurryBGMRemainingTime = 30.f;

	// 결과 화면에서 내 결과에 따라 재생
	UPROPERTY(EditDefaultsOnly, Category = "BGM")
	TObjectPtr<USoundBase> VictoryBGM;

	UPROPERTY(EditDefaultsOnly, Category = "BGM")
	TObjectPtr<USoundBase> DefeatBGM;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BGMAudioComponent;

	// 남은 시간이 HurryBGMRemainingTime이 되는 순간 UpdateBGM을 다시 부르는 타이머
	FTimerHandle HurryBGMTimerHandle;

	// 결과 화면이 떴는지 여부 (이때부터 승리/패배 BGM)
	bool bResultScreenShown = false;

	// 현재 상황에 맞는 BGM을 이 컴퓨터에서 재생한다.
	void UpdateBGM();

	// 지금 틀어야 할 BGM. bKeepCurrent가 true면 지금 곡을 그대로 둔다.
	USoundBase* GetDesiredBGM(bool& bKeepCurrent);

	// 내 게임 결과가 도착하면 결과 화면 BGM을 맞춘다.
	void HandlePlayerGameResultUpdated(const ANAPlayerState* NAPlayerState, EGameResult NewGameResult);

	/* Players */
protected:
	// Player State 관리 Set
	UPROPERTY()
	TSet<const ANAPlayerState*> PlayerStateSet;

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
	UPROPERTY(ReplicatedUsing = OnRep_LobbyCountdownEndServerTime)
	double LobbyCountdownEndServerTime = 0.0;

	UFUNCTION()
	void OnRep_LobbyCountdownEndServerTime();

public:
	FORCEINLINE double GetLobbyCountdownEndServerTime() const { return LobbyCountdownEndServerTime; }

	void SetLobbyCountdownEndServerTime(double NewLobbyCountdownEndServerTime);

	/* Preparation - Timer */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_PreparationEndServerTime)
	double PreparationEndServerTime = 0.0;

	UFUNCTION()
	void OnRep_PreparationEndServerTime();

public:
	FORCEINLINE double GetPreparationEndServerTime() const { return PreparationEndServerTime; }

	void SetPreparationEndServerTime(double NewPreparationEndServerTime);

	/* Play - Timer */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_PlayEndServerTime)
	double PlayEndServerTime = 0.f;

	UFUNCTION()
	void OnRep_PlayEndServerTime();

public:
	FORCEINLINE double GetPlayEndServerTime() const { return PlayEndServerTime; }

	void SetPlayEndServerTime(double NewPlayEndServerTime);

	/* Finished - Game End Reason */
protected:
	// 게임 종료 사유 (Finished 단계에서만 의미 있음)
	UPROPERTY(Replicated)
	EGameEndReason GameEndReason = EGameEndReason::TimerExpired;

public:
	FORCEINLINE EGameEndReason GetGameEndReason() const { return GameEndReason; }

	void SetGameEndReason(EGameEndReason NewGameEndReason);

	/* Finished - Return To Lobby Timer */
protected:
	// 로비로 복귀하는 서버 시각 (0이면 정해지지 않음)
	UPROPERTY(ReplicatedUsing = OnRep_ReturnToLobbyServerTime)
	double ReturnToLobbyServerTime = 0.0;

	UFUNCTION()
	void OnRep_ReturnToLobbyServerTime();

public:
	FORCEINLINE double GetReturnToLobbyServerTime() const { return ReturnToLobbyServerTime; }

	void SetReturnToLobbyServerTime(double NewReturnToLobbyServerTime);

	/* Finished - Result Screen */
public:
	// 모든 클라이언트에 결과 화면 UI 표시 이벤트 송출
	UFUNCTION(NetMulticast, Reliable)
	void MulticastShowResultScreen();

	/* Preparation & Play - Player Role */

	// Player Role Map - ANAPlayerState 포인터를 key로 가지는 플레이어 별 RoleType 관리 Map
	UPROPERTY()
	TMap<ANAPlayerState*, ERoleType> PlayerRoleMap;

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

	/* Play - Alive Student Count */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_AliveStudentCount)
	int32 AliveStudentCount = 0;

	UFUNCTION()
	void OnRep_AliveStudentCount();

public:
	FORCEINLINE int32 GetAliveStudentCount() const { return AliveStudentCount; }

	void SetAliveStudentCount(int32 NewAliveStudentCount);

	// Event Handlers
protected:
	UFUNCTION()
	void HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState);

	/* Play - Min Pass Score */
protected:
	// 합격 최소 점수
	UPROPERTY(ReplicatedUsing = OnRep_MinPassScore)
	int32 MinPassScore = 0;

	UFUNCTION()
	void OnRep_MinPassScore();

public:
	FORCEINLINE int32 GetMinPassScore() const { return MinPassScore; }

	void SetMinPassScore(int32 NewMinPassScore);

	/* Skill - Byakugan */
public:
	// 교수의 백안 사용을 모든 플레이어에게 알린다. 서버가 백안을 승인한 뒤 호출한다.
	// GameState는 always relevant라서 교수와 멀리 떨어진 플레이어에게도 도착한다. (교수 폰의 Multicast는 거리 밖이면 도착하지 않음)
	// 누구에게 보여 줄지는 받는 쪽(UI)이 정한다.
	UFUNCTION(NetMulticast, Reliable)
	void MulticastByakuganUsed(ANAPlayerState* ProfessorPlayerState);

public:
	FORCEINLINE const FNAEditableData& GetEditableData() const { return NAEditableData; }

	void SetEditableData(const FNAEditableData& NewData);

protected:
	UFUNCTION()
	void OnRep_EditableData();

	UPROPERTY(ReplicatedUsing = OnRep_EditableData)
	FNAEditableData NAEditableData;
};
