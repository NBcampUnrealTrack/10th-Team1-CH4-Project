// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NALeaderboardRowWidget.generated.h"

class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNALeaderboardRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetRowData(int32 Rank, const FString& Nickname, int32 Score, bool bIsLocalPlayer, bool bIsAlive);

protected:
	virtual void NativeOnInitialized() override;

private:
	FSlateColor DefaultNicknameColor;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_Rank;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_UserName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_Score;
};
