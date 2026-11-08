// Copyright OneBee Studios. All rights reserved.

#include "UI/NALeaderboardRowWidget.h"

#include "Components/TextBlock.h"

void UNALeaderboardRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	DefaultNicknameColor = TXT_UserName->GetColorAndOpacity();
}

void UNALeaderboardRowWidget::SetRowData(int32 Rank, const FString& Nickname, int32 Score, bool bIsLocalPlayer, bool bIsAlive)
{
	TXT_Rank->SetText(bIsAlive
		? FText::Format(NSLOCTEXT("NALeaderboard", "Rank", "{0}등"), FText::AsNumber(Rank))
		: NSLOCTEXT("NALeaderboard", "Unranked", "—"));
	TXT_Score->SetText(FText::Format(NSLOCTEXT("NALeaderboard", "Score", "{0}점"), FText::AsNumber(Score)));

	TXT_UserName->SetText(FText::FromString(Nickname));
	const FSlateColor LocalNicknameColor(FLinearColor(1.0f, 0.78f, 0.25f));
	TXT_UserName->SetColorAndOpacity(bIsLocalPlayer ? LocalNicknameColor : DefaultNicknameColor);
	SetRenderOpacity(bIsAlive ? 1.0f : 0.7f);
}
