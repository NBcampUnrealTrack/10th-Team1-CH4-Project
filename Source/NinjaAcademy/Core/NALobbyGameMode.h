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

	// 접속 URL 옵션(?Nickname=...)으로 전달된 닉네임을 Login 단계에서 PlayerState에 바로 적용
	// 입장 후 클라이언트의 Server RPC를 기다리지 않아서 다른 플레이어에게 "Unknown"이 보이는 구간이 줄어듦
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
								  const FString& Options, const FString& Portal = TEXT("")) override;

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

	/* Countdown */
protected:
	// UPROPERTY(EditDefaultsOnly, Category = "Times", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float LobbyCountdownDuration;
	// float LobbyCountdownDuration = 5.f;

	// 로비 카운트다운 타이머
	FTimerHandle LobbyCountdownTimerHandle;

protected:
	// 로비 카운트다운 시작 가능 여부
	bool CanStartLobbyCountdown() const;

	// 로비 카운트다운 시작 확인
	void CheckLobbyCountdownStart();

	// 로비 카운트다운 시작
	void StartLobbyCountdown();

	// 로비 카운트다운 중단
	void StopLobbyCountdown();

	// 로비 카운트다운 타이머 만료 콜백
	void HandleLobbyCountdownTimerExpired();

	/* Event Handlers */
protected:
	// 현재 플레이어 수 변경 이벤트 핸들러
	UFUNCTION()
	void HandleCurrentPlayerCountUpdated(int32 NewCurrentPlayerCount);

	// 준비된 플레이어 수 변경 이벤트 핸들러
	UFUNCTION()
	void HandleReadyPlayerCountUpdated(int32 NewReadyPlayerCount);

	/* Game Start */
private:
	// 플레이어들에게 교수 또는 학생의 역할을 규칙에 따라 할당
	void AssignRole();

	/* Debug */
protected:
	// 플레이어 인원 현황 로그 출력
	void PrintPlayerCountLog();
};
