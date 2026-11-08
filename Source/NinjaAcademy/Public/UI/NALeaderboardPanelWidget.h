// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"
#include "NALeaderboardPanelWidget.generated.h"

class UGameEventManager;
class UNALeaderboardRowWidget;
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

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_Rows;

	UPROPERTY(EditDefaultsOnly, Category = "Leaderboard")
	TSubclassOf<UNALeaderboardRowWidget> RowWidgetClass;

	TWeakObjectPtr<UGameEventManager> GameEventManager;
	FTimerHandle RefreshTimer;
};
