// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAGameEndBannerWidget.generated.h"

enum class EGameEndReason : uint8;
class UWidget;
class UWidgetAnimation;
class UWidgetSwitcher;

UCLASS()
class NINJAACADEMY_API UNAGameEndBannerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 종료 사유에 맞는 패널 표시
	void SetGameEndReason(EGameEndReason Reason);

protected:
	// 등장 연출 재생
	virtual void NativeConstruct() override;

private:
	// 종료 사유에 맞는 패널 반환
	UWidget* GetReasonPanel(EGameEndReason Reason) const;

	/* Widgets */
private:
	// 종료 사유별 패널 전환
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WS_ReasonPanels;

	// 종료 사유별 패널 (모두 WS_ReasonPanels의 직속 자식이어야 함)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ReasonPanel_TimerExpired;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ReasonPanel_AllStudentsEliminated;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ReasonPanel_AllProfessorsEliminated;

	// 등장 연출 (WBP에 같은 이름의 애니메이션이 있으면 표시될 때 재생)
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Intro;
};
