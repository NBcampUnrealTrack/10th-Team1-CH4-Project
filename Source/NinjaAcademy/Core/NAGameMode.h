// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/GameModeBase.h"

#include "NAGameMode.generated.h"

class UGameEventManager;
class UGameSettingManager;
class ANAGameState;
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
	// 준비 시간 업데이트 간격
	float PreparationTimeUpdateInterval = 1.f;

	// 준비 타이머
	FTimerHandle PreparationTimeTimerHandle;

protected:
	// 준비 단계 시작
	void StartPreparation();

	// 준비 시간 업데이트
	void UpdatePreparationTime();

	// 준비 단계 종료 이벤트 핸들러
	void OnPreparationFinished();

protected:
	// 플레이어 역할 할당
	void AssignPlayerRoles();

	/* InProgress 단계 */
protected:
	// 게임  시간 업데이트 간격
	float GameTimeUpdateInterval = 1.f;

	// 게임 타이머
	FTimerHandle GameTimeTimerHandle;

protected:
	// 게임 단계 시작
	void StartGame();

	// 게임 시간 업데이트
	void UpdateGameTime();

	// 게임 단계 종료 이벤트 핸들러
	void OnGameFinished();

protected:
	void ReturnToLobby();

private:
	void SwitchSpectatorsWatching(const APlayerState* LostTarget);

	/* Event Handlers */
protected:
	// 모든 학생 제압 완료 이벤트 핸들러
	UFUNCTION()
	void HandleAllStudentsEliminated();

	UFUNCTION()
	void HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState);
};
