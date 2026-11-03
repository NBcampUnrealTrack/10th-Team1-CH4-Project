// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NAHostMenuWidget.generated.h"


class UButton;

UCLASS()
class NINJAACADEMY_API UNAHostMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	// 공개 / 비공개 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Public;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Private;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Style")
	FLinearColor SelectedColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Style")
	FLinearColor UnselectedColor = FLinearColor::Gray;

	// 현재 공개 여부 (기본값: 공개)
	bool bIsPublic = true;

	// 퍼블릭 / 프라이베잇 버튼 클릭 이벤트
	UFUNCTION()
	void HandlePublicClicked();

	UFUNCTION()
	void HandlePrivateClicked();

	// 선택 상태에 따른 UI 갱신 (토글버튼)
	void UpdateVisibilityButtons();

	// 뒤로 가기 버튼 클릭 이벤트
	UFUNCTION()
	void HandleBackClicked();

	// 뒤로 가기 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Back;

	// 돌아갈 메인 메뉴 위젯 클래스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> MainMenuClass;

	// 세션 생성 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_CreateGame;

	// 세션 생성 버튼 클릭 이벤트
	UFUNCTION()
	void HandleCreateGameClicked();


};
