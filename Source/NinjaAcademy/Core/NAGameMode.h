// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/GameModeBase.h"

#include "NAGameMode.generated.h"

class UGameEventManager;
class UGameSettingManager;
class ANAGameState;

UCLASS()
class NINJAACADEMY_API ANAGameMode : public AGameModeBase
{
	GENERATED_BODY()

protected:
	// GameEventManager
	UPROPERTY()
	TObjectPtr<UGameEventManager> GameEventManager;

	// GameSettingManager
	UPROPERTY()
	TObjectPtr<UGameSettingManager> GameSettingManager;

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

public:
	ANAGameMode();

	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void InitGameState() override;

	/* Preparation 단계 */
protected:
	// 준비 시간
	UPROPERTY(EditDefaultsOnly, Category = "Game", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float PreparationTime = 30.f;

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
	// 게임 시간
	UPROPERTY(EditDefaultsOnly, Category = "Game", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float GameTime = 200.f;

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

	/* Event Handlers */
protected:
	// 모든 학생 제압 완료 이벤트 핸들러
	UFUNCTION()
	void HandleAllStudentsEliminated();
};
