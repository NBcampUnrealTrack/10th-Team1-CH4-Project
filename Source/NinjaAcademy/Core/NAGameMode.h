// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/GameModeBase.h"

#include "NAGameMode.generated.h"

class UGameEventManager;
class UGameSettingManager;
class ANAGameState;
enum class EGameEndReason : uint8;
class ANAPlayerState;

UCLASS()
class NINJAACADEMY_API ANAGameMode : public AGameModeBase
{
	GENERATED_BODY()

protected:
	// NAGameState
	UPROPERTY()
	TObjectPtr<ANAGameState> NAGameState;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Maps")
	TSoftObjectPtr<UWorld> LobbyMap;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Roles")
	TSubclassOf<APawn> ProfessorCharacterClass;

	UPROPERTY(EditDefaultsOnly, Category = "Roles")
	TSubclassOf<APawn> StudentCharacterClass;

private:
	bool bProfessorAssigned = false;

	/* Constructor */
public:
	ANAGameMode();

	/* AActor Interface */
protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/* AGameModeBase Interface */
protected:
	virtual void InitGameState() override;

	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	virtual bool CanSpectate_Implementation(APlayerController* Viewer, APlayerState* ViewTarget) override;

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

	/* Preparation 단계 */
protected:
	// 준비 타이머
	FTimerHandle PreparationTimerHandle;

protected:
	// 준비 단계 시작
	void StartPreparation();

	// 준비 타이머 만료 콜백
	void HandlePreparationTimerExpired();

protected:
	// 플레이어 역할 할당
	void AssignPlayerRoles();

	/* Play 단계 */
protected:
	// 플레이 타이머
	FTimerHandle PlayTimerHandle;

protected:
	// 플레이 단계 시작
	void StartPlayPhase();

	void TeleportProfessorToStartLocation();

	// 플레이 타이머 만료 콜백
	void HandlePlayTimerExpired();

	/* Finished 단계 */
protected:
	// 게임 종료 콜백
	void HandleGameFinished();

	// 합격 최소 점수 달성 여부
	bool IsPassingScore(int32 Score) const;

protected:
	// 게임 종료 후 결과 화면을 표시하기까지 기다리는 시간 (초)
	UPROPERTY(EditDefaultsOnly, Category = "Finished", meta = (ClampMin = "0.0"))
	float ResultScreenDelay = 3.f;

	// 결과 화면 표시 대기 타이머
	FTimerHandle ResultScreenTimerHandle;

protected:
	// 결과 화면 표시 대기 완료 콜백 - 모든 클라이언트에 결과 화면 표시를 알리고 로비 복귀 대기 시작
	void HandleResultScreenTimerExpired();

private:
	FTimerHandle ReturnToLobbyTimerHandle;

protected:
	// 로비 복귀
	void ReturnToLobby();

private:
	void SwitchSpectatorsWatching(const APlayerState* LostTarget);

	/* Event Handlers */
protected:
	// 게임 종료 요청 이벤트 핸들러
	UFUNCTION()
	void HandleGameEndRequested(EGameEndReason Reason);

	//
	UFUNCTION()
	void HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState);

protected:
	void StartSpawnDisguiseActors();
};
