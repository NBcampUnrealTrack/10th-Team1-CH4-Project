// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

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

	FORCEINLINE bool IsShowingLoadingScreen() const { return LoadingSlateWidget.IsValid(); }

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LoadingWidget;

	// 뷰포트에 붙인 Slate 위젯. 뗄 때 같은 위젯을 넘겨야 한다.
	TSharedPtr<SWidget> LoadingSlateWidget;

	// 뷰포트에 직접 붙인 다른 위젯보다도 위에 오도록 큰 값을 쓴다.
	static constexpr int32 LoadingScreenZOrder = 10000;
};
