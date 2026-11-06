// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/GameModeBase.h"

#include "NALobbyGameMode.generated.h"

class UGameEventManager;
class UGameSettingManager;
class ANAGameState;
enum class EGamePhase : uint8;

UCLASS()
class NINJAACADEMY_API ANALobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

protected:
	// NAGameState
	UPROPERTY()
	TObjectPtr<ANAGameState> NAGameState;

	/* Constructor */
public:
	ANALobbyGameMode();

	/* AActor Interface */
protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/* AGameModeBase Interface */
protected:
	virtual void InitGameState() override;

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

	/* Lobby */
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Times", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float LobbyCoundownTime = 5.f;

	// 로비 카운트다운 업데이트 간격
	float LobbyCountdownUpdateInterval = 0.1f;

	// 로비 카운트다운 타이머
	FTimerHandle LobbyCountdownTimerHandle;

protected:
	// 로비 카운트다운 시작 가능 여부
	bool CanStartLobbyCountdown() const;

	// 로비 카운트다운 시작 확인
	void CheckLobbyCountdownStart();

	// 로비 카운트다운 시작
	void StartLobbyCountdown();

	// 로비 카운트다운 업데이트
	void UpdateLobbyCountdown();

	// 로비 카운트다운 중단
	void StopLobbyCountdown();

	// 로비 카운트 다운 완료 이벤트 핸들러
	void OnLobbyCountdownCompleted();

	/* Event Handlers */
protected:
	// 현재 플레이어 수 변경 이벤트 핸들러
	UFUNCTION()
	void HandleCurrentPlayerCountUpdated(int32 NewCurrentPlayerCount);

	// 준비된 플레이어 수 변경 이벤트 핸들러
	UFUNCTION()
	void HandleReadyPlayerCountUpdated(int32 NewReadyPlayerCount);

private:
	// 플레이어들에게 교수/학생의 역할을 랜덤하게 할당
	void AssignRole();

	/* Debug */
protected:
	// 플레이어 인원 현황 로그 출력
	void PrintPlayerCountLog();
};
