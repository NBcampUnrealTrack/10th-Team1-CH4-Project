// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/NAResultWidget.h"

#include "NAUIManagerSubsystem.generated.h"

class ANAPlayerState;
class UUserWidget;
class UNACommandInputWidget;
class UNADisguiseListWidget;
class UNASpectatorPanelWidget;
class UNAUIDataAsset;
class UNAGameSettingWidget;
class UNAGameEndBannerWidget;
class UNAPhaseStartBannerWidget;
enum class EGamePhase : uint8;
enum class ERoleType : uint8;

// UI 레이어별 ZOrder (값이 클수록 위에 표시)
enum class ENAUILayer : int32
{
	HUD = 0,             // 로비, 게임 HUD
	CommandInput = 10,   // 커맨드 입력창
	SpectatorPanel = 20, // 관전 패널
	DisguiseList = 30,   // 변신 목록
	GameSetting = 40,    // 게임 설정
	Notification = 50,   // 변신 실패 등 잠시 표시되는 알림
	Screen = 60,         // 메뉴, 결과 화면
	Popup = 100,         // ESC 메뉴, 방 코드 참가 팝업
};

// UI 레이어를 AddToPlayerScreen에 넘길 ZOrder 값으로 변환
constexpr int32 ToZOrder(ENAUILayer Layer)
{
	return static_cast<int32>(Layer);
}

UCLASS()
class NINJAACADEMY_API UNAUIManagerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	// 메인 메뉴 화면 표시
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowMainMenu();

	// 방 만들기 화면 표시
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowHostMenu();

	// 방 찾기 화면 표시
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowFindMenu();

	// 방 코드 참가 팝업 표시
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowJoinMenu();

	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowEscMenu();

	// 설정 메뉴 팝업 표시. 다른 팝업(ESC 메뉴 등) 위에서 열면 닫을 때 그 팝업으로 돌아간다
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowSettingsMenu();

	// 설정 메뉴 닫기. 열기 전에 떠 있던 팝업이 있으면 다시 띄운다
	UFUNCTION(BlueprintCallable, Category = "UI")
	void CloseSettingsMenu();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowDisguiseList();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void HideDisguiseList();

	UFUNCTION(BlueprintCallable, Category = "UI")
	UNAResultWidget* ShowMatchResults(
		bool bProfessorWon,
		const TArray<FNAStudentResult>& Students,
		const TArray<FNAProfessorResult>& Professors);

	// UI 화면 표시
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowScreen(TSubclassOf<UUserWidget> WidgetClass);

	// HUD 표시
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowHUD(TSubclassOf<UUserWidget> WidgetClass);

	// 커맨드 입력 표시
	UNACommandInputWidget* ShowCommandInput();

	// 관전 패널 표시
	UUserWidget* ShowSpectatorPanel();

	// 현재 UI 화면 닫기
	UFUNCTION(BlueprintCallable, Category = "UI")
	void CloseCurrentScreen();

	// HUD 숨기기
	void HideHUD();

	// 커맨드 입력창 숨기기
	void HideCommandInput();

	// 관전 패널 숨기기
	void HideSpectatorPanel();

	// 현재 UI를 반환하는 Getter
	FORCEINLINE UUserWidget* GetCurrentScreen() const { return CurrentScreen.Get(); }

	// 팝업 표시
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowPopup(TSubclassOf<UUserWidget> WidgetClass);

	// 팝업 닫기
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ClosePopup();

	void ShowDisguiseFail();

	void ShowSuccessCopyRoomCode();

	// 백안 알림 표시. FNASystemData::ByakuganNoticeDuration이 지나면 사라지고, 떠 있는 중에 다시 오면 시간을 다시 센다.
	void ShowByakuganNotice();

	// 게임 설정 창 열기/닫기 (bEditable: 방장이면 true → +/- 버튼과 커서 표시)
	void ShowGameSetting(bool bEditable);
	void HideGameSetting();

	// 게임 종료 후 결과 화면 전까지 "시험 종료!" 배너 표시/숨기기
	void ShowGameEndBanner();
	void HideGameEndBanner();

	// 안내 배너 표시/숨기기
	void ShowPhaseStartBanner(EGamePhase Phase);
	void HidePhaseStartBanner();

private:
	void HandleGamePhaseUpdated(EGamePhase Phase);

	// 교수가 백안을 쓰면 그 교수 본인을 뺀 모든 플레이어(학생, 관전자, 다른 교수)에게 알림을 띄운다.
	void HandleByakuganUsed(const ANAPlayerState* ProfessorPlayerState);

	// 단계 시작 안내 배너가 내 역할을 기다리는 중이면, 내 역할이 정해질 때 배너를 표시한다.
	void HandlePlayerRoleTypeUpdated(const ANAPlayerState* PlayerState, ERoleType NewRoleType);

	// 단계와 역할에 맞는 단계 시작 안내 배너를 만들어 표시
	void CreatePhaseStartBanner(EGamePhase Phase, ERoleType Role);

	// 현재 GameState로 결과를 정리해 결과 화면을 표시하거나, 이미 표시되어 있으면 갱신함
	void RefreshMatchResults();

	// 위젯 클래스 목록 (GameInstance의 UIDataAsset, GameInstance::Init에서 유효성 보장)
	UPROPERTY()
	TObjectPtr<const UNAUIDataAsset> UIDataAsset;

	UPROPERTY(Transient)
	TObjectPtr<UNADisguiseListWidget> CurrentDisguiseList;

	UPROPERTY(Transient)
	TObjectPtr<UNASpectatorPanelWidget> CurrentSpectatorPanel = nullptr;

	// 현재 화면에 표시 중인 스크린,
	// (Transient)는 변수를 실행 중에만 사용하고 저장 데이터에는 기록하지 않음.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentScreen = nullptr;

	// 현재 화면에 표시 중인 HUD
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentHUD = nullptr;

	// 현재 화면에 표시 중인 커맨드 입력창
	UPROPERTY(Transient)
	TObjectPtr<UNACommandInputWidget> CurrentCommandInput = nullptr;

	// 현재 화면에 표시 중인 팝업
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentPopup = nullptr;

	// 설정 메뉴를 열기 직전에 떠 있던 팝업 클래스 (설정 메뉴를 닫으면 다시 띄운다)
	UPROPERTY(Transient)
	TSubclassOf<UUserWidget> PopupClassBeforeSettings;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentDisguiseFail;

	FTimerHandle DisguiseFailTimer;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentSuccessCopyRoomCode;

	FTimerHandle SuccessCopyRoomCodeTimer;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentByakuganNotice;

	FTimerHandle ByakuganNoticeTimer;

	UPROPERTY(Transient)
	TObjectPtr<UNAGameSettingWidget> CurrentGameSetting;

	// 현재 화면에 표시 중인 "시험 종료!" 배너
	UPROPERTY(Transient)
	TObjectPtr<UNAGameEndBannerWidget> CurrentGameEndBanner;

	// 현재 화면에 표시 중인 단계 시작 안내 배너
	UPROPERTY(Transient)
	TObjectPtr<UNAPhaseStartBannerWidget> CurrentPhaseStartBanner;

	// 안내 배너를 띄운(또는 띄울) 단계. 같은 단계에서 다시 띄우지 않기 위해 기억한다.
	EGamePhase PhaseStartBannerPhase{};

	// 내 역할이 아직 정해지지 않아 안내 배너 표시를 기다리는 중
	bool bPhaseStartBannerWaitingForRole = false;
};
