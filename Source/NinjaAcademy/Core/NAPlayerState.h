// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GamePhase.h"
#include "Data/Enum/GameResult.h"
#include "Data/Enum/RoleType.h"
#include "Data/Struct/DisguiseStruct.h"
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
	// 변신 대상 ID별 획득 점수. 서버와 이 학생의 클라이언트에만 값이 있다. (다른 플레이어에게는 복제되지 않음)
	TMap<FName, int32> GetDisguisePoints() const;
	FORCEINLINE bool IsDisguising() const { return bIsDisguising; }
	FORCEINLINE bool IsAlive() const { return bIsAlive; }

	/* Professor */
	FORCEINLINE int32 GetProfessorScore() const { return ProfessorScore; }

public:
	/* Common */
	void SetPlayerNickname(const FString& NewNickname);
	// 서버에서만 호출한다. 클라이언트에서 호출하면 무시된다.
	void SetRoleType(ERoleType NewRoleType);
	// 서버에서만 호출한다. 클라이언트에서 호출하면 무시된다.
	void SetReady(bool bNewReadyState);
	// 서버에서만 호출한다. 클라이언트에서 호출하면 무시된다.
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
	// 서버에서만 호출한다. 클라이언트에서 호출하면 무시된다.
	void AddStudentScore(int32 ScoreChange);
	// 서버에서만 호출한다. 이 대상의 기존 점수보다 높을 때만 기록하고, 늘어난 만큼 학생 점수에 더한다.
	void SetDisguisePoint(FName ObjectName, int32 DisguisePoint);
	// 서버에서만 호출한다. 클라이언트에서 호출하면 무시된다.
	void SetDisguising(bool bNewDisguisingState);
	// 서버에서만 호출한다. 클라이언트에서 호출하면 무시된다.
	void SetAlive(bool bNewAliveState);

	/* Professor */
	// 서버에서만 호출한다. 클라이언트에서 호출하면 무시된다.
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

	// 클라이언트가 값을 직접 보낼 수 있던 Server RPC. 클라이언트는 조작될 수 있으므로 사용하지 않는다.
	// 이 기능이 필요하면 클라에서 서버로 직접 데이터를 보내지 말고, 서버에서 서버가 가진 데이터로 판정하는 기능을 만들 것
	// UFUNCTION(Server, Reliable)
	// void ServerSetRoleType(ERoleType NewRoleType);
	//
	// UFUNCTION(Server, Reliable)
	// void ServerSetReady(bool bNewReadyState);
	//
	// UFUNCTION(Server, Reliable)
	// void ServerSetGameResult(EGameResult NewGameResult);

	/* Student */
	UFUNCTION()
	void OnRep_SetStudentScore();

	UFUNCTION()
	void OnRep_SetDisguising();

	UFUNCTION()
	void OnRep_SetAlive();

	UFUNCTION()
	void OnRep_DisguisePoints();

	// 클라이언트가 값을 직접 보낼 수 있던 Server RPC. 클라이언트는 조작될 수 있으므로 사용하지 않는다.
	// 이 기능이 필요하면 클라에서 서버로 직접 데이터를 보내지 말고, 서버에서 서버가 가진 데이터로 판정하는 기능을 만들 것
	// UFUNCTION(Server, Reliable)
	// void ServerSetDisguising(bool bNewDisguisingState);
	//
	// UFUNCTION(Server, Reliable)
	// void ServerSetAlive(bool bNewAliveState);

	/* Professor */
	UFUNCTION()
	void OnRep_SetProfessorScore();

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

	// 변신 대상별 획득 점수. 이 학생의 변신 목록 UI에만 필요하므로 본인에게만 복제한다.
	UPROPERTY(ReplicatedUsing = OnRep_DisguisePoints)
	TArray<FDisguisePointEntry> DisguisePoints;

	/* Professor Data */
	UPROPERTY(ReplicatedUsing = OnRep_SetProfessorScore)
	int32 ProfessorScore = 0;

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
