// Copyright OneBee Studios. All rights reserved.

#include "UI/NALeaderboardRowWidget.h"

#include "Components/TextBlock.h"

void UNALeaderboardRowWidget::SetRowData(int32 Rank, const FString& Nickname, int32 Score, bool bIsLocalPlayer, bool bIsAlive)
{
	TXT_Rank->SetText(FText::Format(NSLOCTEXT("NALeaderboard", "Rank", "{0}등"), FText::AsNumber(Rank)));
	TXT_Score->SetText(FText::Format(NSLOCTEXT("NALeaderboard", "Score", "{0}점"), FText::AsNumber(Score)));

	FText NicknameText = FText::FromString(Nickname);
	if (bIsLocalPlayer)
	{
		NicknameText = FText::Format(NSLOCTEXT("NALeaderboard", "LocalPlayer", "{0} (나)"), NicknameText);
	}
	if (!bIsAlive)
	{
		NicknameText = FText::Format(NSLOCTEXT("NALeaderboard", "Eliminated", "{0} (탈락)"), NicknameText);
	}
	TXT_UserName->SetText(NicknameText);
	SetRenderOpacity(bIsAlive ? 1.0f : 0.7f);
}
