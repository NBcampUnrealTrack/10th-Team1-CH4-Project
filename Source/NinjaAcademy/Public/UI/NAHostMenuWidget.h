// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAHostMenuWidget.generated.h"

class UNAButton;
class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNAHostMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	/* 공개 여부 설정 */
protected:
	// 공개 / 비공개 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Public;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Private;

	// 현재 공개 여부 (기본값: 공개 → 처음에는 공개 버튼이 눌린 상태로 시작)
	bool bIsPublic = true;

protected:
	// 퍼블릭 / 프라이베잇 버튼 클릭 이벤트
	UFUNCTION()
	void HandlePublicClicked();

	UFUNCTION()
	void HandlePrivateClicked();

	// 선택 상태에 따른 UI 갱신 (둘 중 하나만 선택)
	void UpdateVisibilityButtons();

	/* 최대 인원 수 설정 */
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_IncreaseMaxPlayers;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_DecreaseMaxPlayers;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_MaxPlayers;

protected:
	UFUNCTION()
	void HandleIncreaseMaxPlayersClicked();

	UFUNCTION()
	void HandleDecreaseMaxPlayersClicked();

	void UpdatedMaxPlayersTextBlock();

	/* 교수 수 설정 */
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_IncreaseProfessorCount;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_DecreaseProfessorCount;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_ProfessorCount;

protected:
	UFUNCTION()
	void HandleIncreaseProfessorCountClicked();

	UFUNCTION()
	void HandleDecreaseProfessorCountClicked();

	void UpdatedProfessorCountTextBlock();

	/* 인원 수 설정 공통 */
protected:
	// 최대 인원 수 / 교수 수 텍스트와 버튼 활성화 상태를 모두 갱신
	void RefreshPlayerCountSettings();

	// 제약을 어기게 되는 증감 버튼은 비활성화
	void UpdatePlayerCountButtons();

	/* 뒤로가기 */
protected:
	// 뒤로 가기 버튼 클릭 이벤트

	// 뒤로 가기 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Back;

	// 돌아갈 메인 메뉴 위젯 클래스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> MainMenuClass;

protected:
	UFUNCTION()
	void HandleBackClicked();

	/* 게임 생성 */
protected:
	// 세션 생성 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_CreateGame;

protected:
	// 세션 생성 버튼 클릭 이벤트
	UFUNCTION()
	void HandleCreateGameClicked();
};
