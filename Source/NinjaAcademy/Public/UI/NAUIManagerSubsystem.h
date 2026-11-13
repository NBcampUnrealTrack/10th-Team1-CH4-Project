// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/NAResultWidget.h"

#include "NAUIManagerSubsystem.generated.h"

class UUserWidget;
class UNACommandInputWidget;
class UNADisguiseListWidget;
class UNASpectatorPanelWidget;
enum class EGamePhase : uint8;

// 조작 가이드 토글 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnKeyGuideToggled,
	bool // bExpanded
);

UCLASS()
class NINJAACADEMY_API UNAUIManagerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowEscMenu();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowDisguiseList();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void HideDisguiseList();

	UFUNCTION(BlueprintCallable, Category = "UI")
	UNAResultWidget* ShowMatchResults(bool bProfessorWon, const TArray<FNAStudentResult>& Students,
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

private:
	void HandleGamePhaseUpdated(EGamePhase Phase);

	UPROPERTY()
	TSoftClassPtr<UUserWidget> EscMenuClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_EscMenu.WBP_EscMenu_C"))};

	UPROPERTY()
	TSoftClassPtr<UNAResultWidget> ResultScreenClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_ResultScreen.WBP_ResultScreen_C"))};

	UPROPERTY()
	TSoftClassPtr<UUserWidget> GameHUDClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_GameHUDWidget.WBP_GameHUDWidget_C"))};

	UPROPERTY()
	TSoftClassPtr<UUserWidget> LobbyHUDClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_LobbyHUDWidget.WBP_LobbyHUDWidget_C"))};

	UPROPERTY()
	TSoftClassPtr<UNADisguiseListWidget> DisguiseListClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_DisguiseList.WBP_DisguiseList_C"))};

	UPROPERTY(Transient)
	TObjectPtr<UNADisguiseListWidget> CurrentDisguiseList;

	UPROPERTY()
	TSoftClassPtr<UNASpectatorPanelWidget> SpectatorPanelClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_SpectatorPanel.WBP_SpectatorPanel_C"))};

	UPROPERTY(Transient)
	TObjectPtr<UNASpectatorPanelWidget> CurrentSpectatorPanel = nullptr;

	// 현재 화면에 표시 중인 스크린,
	// (Transient)는 변수를 실행 중에만 사용하고 저장 데이터에는 기록하지 않음.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentScreen = nullptr;

	// 현재 화면에 표시 중인 HUD
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentHUD = nullptr;

	UPROPERTY()
	TSoftClassPtr<UNACommandInputWidget> CommandInputClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_CommandInput.WBP_CommandInput_C"))};

	// 현재 화면에 표시 중인 커맨드 입력창
	UPROPERTY(Transient)
	TObjectPtr<UNACommandInputWidget> CurrentCommandInput = nullptr;

	// 현재 화면에 표시 중인 팝업
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentPopup = nullptr;

	// ==============================
	// 조작 가이드
public:
	// 조작 가이드 토글 이벤트
	FOnKeyGuideToggled OnKeyGuideToggled;

protected:
	// 조작가이드 확장 여부
	bool bIsKeyGuideExpanded = true;

public:
	FORCEINLINE bool IsKeyGuideExpanded() const { return bIsKeyGuideExpanded; };

	void ToggleKeyGuide();
};
