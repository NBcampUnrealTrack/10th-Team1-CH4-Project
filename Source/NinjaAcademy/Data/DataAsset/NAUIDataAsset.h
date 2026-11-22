// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DataAsset.h"

#include "NAUIDataAsset.generated.h"

class USoundBase;
class UUserWidget;
class UNAResultWidget;
class UNACommandInputWidget;
class UNADisguiseListWidget;
class UNASpectatorPanelWidget;
class UNAGameSettingWidget;
class UNAGameEndBannerWidget;
class UNAPhaseStartBannerWidget;
class UNASettingsMenuWidget;

// UIManagerSubsystem이 띄우는 위젯 클래스 목록
// GameInstance BP에서 지정하며, 쿡 시 여기서 참조한 WBP가 함께 패키징된다
UCLASS()
class NINJAACADEMY_API UNAUIDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "UI|Menu")
	TSoftClassPtr<UUserWidget> MainMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Menu")
	TSoftClassPtr<UUserWidget> HostMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Menu")
	TSoftClassPtr<UUserWidget> FindMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Menu")
	TSoftClassPtr<UUserWidget> JoinMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> EscMenuClass;

	// 설정 메뉴 팝업 (메인 메뉴, ESC 메뉴에서 연다)
	UPROPERTY(EditDefaultsOnly, Category = "UI|Menu")
	TSoftClassPtr<UNASettingsMenuWidget> SettingsMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UNAResultWidget> ResultScreenClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> GameHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> LobbyHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UNADisguiseListWidget> DisguiseListClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UNASpectatorPanelWidget> SpectatorPanelClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UNACommandInputWidget> CommandInputClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> DisguiseFailClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> ByakuganNoticeClass;

	// 백안 알림이 뜰 때 재생하는 2D 사운드. 비워 두면 소리 없이 알림만 띄운다.
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TSoftObjectPtr<USoundBase> ByakuganNoticeSound;

	// 레벨을 이동하는 동안 화면을 가리는 로딩 화면 (LoadingScreenManager가 뷰포트에 직접 붙인다)
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> LoadingScreenClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UNAGameSettingWidget> GameSettingClass;

	// 게임 종료 후 결과 화면 전까지 표시하는 "시험 종료!" 배너
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UNAGameEndBannerWidget> GameEndBannerClass;

	// 각 단계(준비/시험)가 시작될 때 내 역할 및 목적을 알려주는 안내 배너
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UNAPhaseStartBannerWidget> PhaseStartBannerClass;

	// 코드 복사 알림
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> SuccessCopyRoomCodeClass;
};
