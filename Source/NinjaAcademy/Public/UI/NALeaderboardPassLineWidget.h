// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NALeaderboardPassLineWidget.generated.h"

class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNALeaderboardPassLineWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetMinPassScore(int32 MinPassScore);

private:
	// 합격선 글자 (없으면 선만 표시)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_PassLine;
};
