// Copyright OneBee Studios. All rights reserved.

#include "UI/NALeaderboardPassLineWidget.h"

#include "Components/TextBlock.h"

void UNALeaderboardPassLineWidget::SetMinPassScore(int32 MinPassScore)
{
	if (Txt_PassLine)
	{
		Txt_PassLine->SetText(FText::Format(NSLOCTEXT("NALeaderboard", "PassLine", "합격선 {0}점"), FText::AsNumber(MinPassScore)));
	}
}
