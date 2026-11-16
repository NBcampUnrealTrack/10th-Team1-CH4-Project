// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"

#include "NALeaderboardPanelWidget.generated.h"

class UGameEventManager;
class UNALeaderboardPassLineWidget;
class UNALeaderboardRowWidget;
class UTextBlock;
class UVerticalBox;

UCLASS()
class NINJAACADEMY_API UNALeaderboardPanelWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void QueueRefresh();
	void RefreshRows();

	// 합격 구분선을 현재 위치에 추가 (한 번 만든 후 재사용)
	void AddPassLine(int32 MinPassScore);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_Rows;

	// 합격 점수 표시
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_PassScore;

	UPROPERTY(EditDefaultsOnly, Category = "Leaderboard")
	TSubclassOf<UNALeaderboardRowWidget> RowWidgetClass;

	// 합격 구분선 위젯
	UPROPERTY(EditDefaultsOnly, Category = "Leaderboard")
	TSubclassOf<UNALeaderboardPassLineWidget> PassLineWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UNALeaderboardPassLineWidget> PassLineWidget;

	TWeakObjectPtr<UGameEventManager> GameEventManager;
	FTimerHandle RefreshTimer;
};
