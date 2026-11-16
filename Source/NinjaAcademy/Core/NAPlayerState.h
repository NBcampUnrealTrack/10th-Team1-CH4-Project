// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GamePhase.h"
#include "Data/Enum/GameResult.h"
#include "Data/Enum/RoleType.h"
#include "GameFramework/PlayerState.h"

#include "NAPlayerState.generated.h"

class UGameEventManager;
class UNASaveGame;
class UWorld;

UCLASS()
class NINJAACADEMY_API ANAPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ANAPlayerState();

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void PostNetInit() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	virtual void CopyProperties(APlayerState* NewPlayerState) override;

	virtual void ClientInitialize(AController* C) override;

	/* Save */
protected:
	// 로드된 세이브 적용
	void ApplyLoadedSaveGame();

public:
	/* Common */
	FORCEINLINE const FString GetNickname() const { return PlayerNickname; }
	FORCEINLINE ERoleType GetRoleType() const { return RoleType; }
	FORCEINLINE bool IsReady() const { return bIsReady; }
	FORCEINLINE EGameResult GetGameResult() const { return GameResult; }

	/* Student */
	FORCEINLINE int32 GetStudentScore() const { return StudentScore; }
	FORCEINLINE const TMap<FName, int32> GetDisguisePoints() const { return DisguisePoints; }
	FORCEINLINE bool IsDisguising() const { return bIsDisguising; }
	FORCEINLINE bool IsAlive() const { return bIsAlive; }

	/* Professor */
	FORCEINLINE int32 GetProfessorScore() const { return ProfessorScore; }

public:
	/* Common */
	void SetPlayerNickname(const FString& NewNickname);
	void SetRoleType(ERoleType NewRoleType);
	void SetReady(bool bNewReadyState);
	void SetGameResult(EGameResult NewGameResult);

	// Nickname
	static const ANAPlayerState* GetLocalViewerPlayerState(const UWorld* World);
	static bool ShouldHideNickname(ERoleType ViewerRole, ERoleType TargetRole);
	void RefreshAllCharacterVisibility() const; // 로컬 플레이어 시점으로 모든 플레이어 투명화 설정
	void RefreshAllNicknameVisibility() const;  // 로컬 플레이어 시점으로 모든 플레이어 닉네임 설정

	// test
	/*void RefreshAllCharacterVisibility();
	void SetAllCharacterVisibility(EGamePhase GamePhase);*/

	/* Student */
	void AddStudentScore(int32 ScoreChange);
	void SetDisguisePoint(FName ObjectName, int32 DisguisePoint);
	void SetDisguising(bool bNewDisguisingState);
	void SetAlive(bool bNewAliveState);

	/* Professor */
	void AddProfessorScore(int32 ScoreChange);

protected:
	void HandlePlayerRoleTypeUpdated(const ANAPlayerState* UpdatedPlayerState, ERoleType NewRoleType); // 로컬 플레이어 시점에서 처리
	void HandleGamePhaseUpdated(EGamePhase NewGamePhase);

protected:
	/* Common */
	UFUNCTION()
	void OnRep_SetPlayerNickname();

	UFUNCTION()
	void OnRep_SetRoleType();

	UFUNCTION()
	void OnRep_SetReady();

	UFUNCTION()
	void OnRep_SetGameResult();

	UFUNCTION(Server, Reliable)
	void ServerSetPlayerNickname(const FString& NewNickname);

	UFUNCTION(Server, Reliable)
	void ServerSetRoleType(ERoleType NewRoleType);

	UFUNCTION(Server, Reliable)
	void ServerSetReady(bool bNewReadyState);

	UFUNCTION(Server, Reliable)
	void ServerSetGameResult(EGameResult NewGameResult);

	/* Student */
	UFUNCTION()
	void OnRep_SetStudentScore();

	UFUNCTION()
	void OnRep_SetDisguising();

	UFUNCTION()
	void OnRep_SetAlive();

	UFUNCTION(Server, Reliable)
	void ServerSetStudentScore(int32 NewStudentScore);

	UFUNCTION(Server, Reliable)
	void ServerSetDisguising(bool bNewDisguisingState);

	UFUNCTION(Server, Reliable)
	void ServerSetAlive(bool bNewAliveState);

	/* Professor */
	UFUNCTION()
	void OnRep_SetProfessorScore();

	UFUNCTION(Server, Reliable)
	void ServerSetProfessorScore(int32 NewProfessorScore);

	/* Members */
protected:
	/* Common Data */
	UPROPERTY(ReplicatedUsing = OnRep_SetPlayerNickname)
	FString PlayerNickname = "Unknown";

	UPROPERTY(ReplicatedUsing = OnRep_SetRoleType)
	ERoleType RoleType = ERoleType::None;

	UPROPERTY(ReplicatedUsing = OnRep_SetReady)
	bool bIsReady = false;

	UPROPERTY(ReplicatedUsing = OnRep_SetGameResult)
	EGameResult GameResult = EGameResult::None;

	/* Student Data */
	UPROPERTY(ReplicatedUsing = OnRep_SetStudentScore)
	int32 StudentScore = 0;

	UPROPERTY(ReplicatedUsing = OnRep_SetDisguising)
	bool bIsDisguising = false;

	UPROPERTY(ReplicatedUsing = OnRep_SetAlive)
	bool bIsAlive = true;

	/* Professor Data */
	UPROPERTY(ReplicatedUsing = OnRep_SetProfessorScore)
	int32 ProfessorScore = 0;

private:
	TMap<FName, int32> DisguisePoints;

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
};
