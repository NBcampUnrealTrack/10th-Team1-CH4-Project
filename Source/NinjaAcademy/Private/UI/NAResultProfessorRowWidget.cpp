// Copyright OneBee Studios. All rights reserved.

#include "UI/NAResultProfessorRowWidget.h"

#include "Components/TextBlock.h"
#include "UI/Common/NAPanel.h"

void UNAResultProfessorRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	DefaultNicknameColor = Txt_Name->GetColorAndOpacity();
}

void UNAResultProfessorRowWidget::SetRowData(const FNAProfessorResult& Result)
{
	Txt_Name->SetText(Result.Nickname);
	Txt_SubduedCount->SetText(FText::Format(SubduedFormat, FText::AsNumber(Result.SubduedCount)));

	ApplyLocalPlayerStyle(Result.bIsLocalPlayer);
}

void UNAResultProfessorRowWidget::ApplyLocalPlayerStyle(bool bIsLocalPlayer)
{
	NAPanel_Row->SetFillColor(bIsLocalPlayer ? LocalRowFillColor : DefaultRowFillColor);
	NAPanel_Row->SetOutlineColor(bIsLocalPlayer ? LocalRowOutlineColor : DefaultRowOutlineColor);

	Txt_Name->SetColorAndOpacity(bIsLocalPlayer ? FSlateColor(LocalNicknameColor) : DefaultNicknameColor);

	if (Txt_LocalTag)
	{
		Txt_LocalTag->SetVisibility(bIsLocalPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
