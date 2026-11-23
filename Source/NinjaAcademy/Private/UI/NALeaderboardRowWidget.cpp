// Copyright OneBee Studios. All rights reserved.

#include "UI/NALeaderboardRowWidget.h"

#include "Components/TextBlock.h"
#include "UI/Common/NAPanel.h"

void UNALeaderboardRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	DefaultNicknameColor = Txt_UserName->GetColorAndOpacity();
}

void UNALeaderboardRowWidget::SetRowData(int32 Rank, const FString& Nickname, int32 Score, bool bIsLocalPlayer, bool bIsAlive)
{
	Txt_Rank->SetText(bIsAlive
						  ? FText::Format(RankFormat, FText::AsNumber(Rank))
						  : EliminatedRankText);
	Txt_Score->SetText(FText::Format(ScoreFormat, FText::AsNumber(Score)));

	Txt_UserName->SetText(FText::FromString(Nickname));

	ApplyLocalPlayerStyle(bIsLocalPlayer);
	SetRenderOpacity(bIsAlive ? 1.0f : EliminatedOpacity);
}

void UNALeaderboardRowWidget::ApplyLocalPlayerStyle(bool bIsLocalPlayer)
{
	NAPanel_Row->SetFillColor(bIsLocalPlayer ? LocalRowFillColor : DefaultRowFillColor);
	NAPanel_Row->SetOutlineColor(bIsLocalPlayer ? LocalRowOutlineColor : DefaultRowOutlineColor);

	Txt_UserName->SetColorAndOpacity(bIsLocalPlayer ? FSlateColor(LocalNicknameColor) : DefaultNicknameColor);

	if (Txt_LocalTag)
	{
		Txt_LocalTag->SetVisibility(bIsLocalPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
