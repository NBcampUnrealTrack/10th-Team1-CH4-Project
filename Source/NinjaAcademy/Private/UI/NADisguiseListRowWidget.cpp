// Copyright OneBee Studios. All rights reserved.

#include "UI/NADisguiseListRowWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

void UNADisguiseListRowWidget::SetRowData(const FDisguiseListEntry& Entry)
{
	// 텍스트 설정
	Txt_Name->SetText(Entry.DisplayName);
	Txt_EarnedScore->SetText(FText::AsNumber(Entry.EarnedScore));
	Txt_MaxScore->SetText(FText::AsNumber(Entry.MaxScore));

	// 체크박스 이미지 설정
	if (Entry.bCompleted)
	{
		Img_Checkbox->SetBrush(CompletedCheckboxBrush);
	}
	else if (Entry.EarnedScore > 0)
	{
		Img_Checkbox->SetBrush(PartialCheckboxBrush);
	}
	else
	{
		Img_Checkbox->SetBrush(EmptyCheckboxBrush);
	}
}
