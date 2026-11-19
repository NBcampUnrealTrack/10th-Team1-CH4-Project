// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "LoadingScreenManager.generated.h"

class SWidget;
class UUserWidget;
class UWorld;
struct FWorldContext;

/**
 * 레벨을 이동하는 동안 로딩 화면으로 화면을 가리는 서브시스템
 * - 하드 이동(OpenLevel, ClientTravel)과 Seamless 이동(ServerTravel)을 엔진 델리게이트로 감지해서 로딩 화면을 띄운다.
 * - 로딩 위젯은 뷰포트에 직접 붙인다. AddToViewport/AddToPlayerScreen으로 붙인 위젯은 월드가 사라질 때 자동으로 제거되어 이동 중에 사라지기 때문이다.
 * - 뷰포트에 직접 붙인 위젯은 플레이어 화면에 붙인 위젯(HUD, 팝업 등)보다 위에 그려진다.
 */
UCLASS()
class NINJAACADEMY_API ULoadingScreenManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	// 하드 이동(OpenLevel, ClientTravel, 접속 실패 후 기본 맵 복귀 등)이 시작될 때
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);

	// Seamless 이동(ServerTravel)이 시작될 때. Seamless 이동에서는 PreLoadMap이 발생하지 않는다.
	void HandleSeamlessTravelStart(UWorld* CurrentWorld, const FString& MapName);

	// 목적지 맵 로드가 끝났을 때 (두 이동 공통. Seamless 이동의 중간 전환 맵에서는 발생하지 않는다)
	void HandlePostLoadMap(UWorld* LoadedWorld);

	// 델리게이트가 전역이라 PIE에서 여러 인스턴스를 띄우면 다른 인스턴스의 이동도 들어온다. 이 GameInstance의 월드인지 확인한다.
	bool IsOwnWorld(const UWorld* World) const;

	void ShowLoadingScreen();
	void HideLoadingScreen();

	// 떠 있는 로딩 화면을 지금 바로 한 번 그린다. 게임 스레드가 멈추기 직전(하드 이동)에 쓴다.
	void ForceDrawLoadingScreen();

	// 목적지 맵 로드가 끝나면 준비 조건을 주기적으로 확인한다.
	// 최소 유지 시간이 지나고 준비 조건이 채워지거나, 최대 유지 시간이 지나면 로딩 화면을 끈다.
	void StartReadyCheck(UWorld* LoadedWorld);
	void StopReadyCheck();
	bool TickReadyCheck(float DeltaTime);

	// 로딩 화면을 걷어도 될 만큼 월드가 준비되었는지 (GameState, 로컬 PlayerController, 텍스처/메시 스트리밍)
	bool IsWorldReady() const;

	FORCEINLINE bool IsShowingLoadingScreen() const { return LoadingSlateWidget.IsValid(); }

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LoadingWidget;

	// 뷰포트에 붙인 Slate 위젯. 뗄 때 같은 위젯을 넘겨야 한다.
	TSharedPtr<SWidget> LoadingSlateWidget;

	// 뷰포트에 직접 붙인 다른 위젯보다도 위에 오도록 큰 값을 쓴다.
	static constexpr int32 LoadingScreenZOrder = 10000;

	// 준비 조건을 확인할 월드 (로드가 끝난 목적지 맵)
	TWeakObjectPtr<UWorld> ReadyCheckWorld;

	// 목적지 맵 로드가 끝난 실제 시각(FPlatformTime::Seconds). 월드 시간은 일시정지 등에 영향을 받으므로 쓰지 않는다.
	double MapLoadedTime = 0.0;

	// 맵 로드 후 로딩 화면을 최소한/최대한 유지하는 시간(초). FNASystemData에서 읽는다.
	float MinHoldTime = 0.f;
	float MaxHoldTime = 0.f;

	// 월드가 바뀌는 중에도 돌아가도록 월드 타이머 대신 Core Ticker를 쓴다.
	FTSTicker::FDelegateHandle ReadyCheckTickerHandle;

	// 준비 조건을 확인하는 간격(초)
	static constexpr float ReadyCheckInterval = 0.1f;
};
