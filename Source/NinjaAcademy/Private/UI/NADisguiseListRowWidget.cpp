// Copyright OneBee Studios. All rights reserved.

#include "UI/NADisguiseListRowWidget.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Components/TextBlock.h"

namespace
{
	const FSlateColor ActiveTextColor(FLinearColor::FromSRGBColor(FColor(53, 39, 28)));
	const FSlateColor CompletedTextColor(FLinearColor::FromSRGBColor(FColor(139, 139, 139)));
}

void UNADisguiseListRowWidget::SetRowData(const FDisguiseListEntry& Entry)
{
	TXT_DisguiseListCheckbox->SetText(FText::FromString(Entry.bCompleted ? TEXT("\u2713") : TEXT("\u25A1")));
	TXT_DisguiseListName->SetText(Entry.DisplayName);

	FNumberFormattingOptions PointFormat;
	PointFormat.SetAlwaysSign(true);
	TXT_DisguiseListPoint->SetText(FText::AsNumber(Entry.Point, &PointFormat));

	const FSlateColor TextColor = Entry.bCompleted ? CompletedTextColor : ActiveTextColor;
	TXT_DisguiseListCheckbox->SetColorAndOpacity(TextColor);
	TXT_DisguiseListName->SetColorAndOpacity(TextColor);
	TXT_DisguiseListPoint->SetColorAndOpacity(TextColor);

	FSlateBrush StrikeBrush = FSlateNoResource();
	if (Entry.bCompleted)
	{
		StrikeBrush = FSlateColorBrush(CompletedTextColor);
		StrikeBrush.SetImageSize(FVector2f(1.0f, 1.0f));
	}

	TXT_DisguiseListName->SetStrikeBrush(StrikeBrush);
	TXT_DisguiseListPoint->SetStrikeBrush(StrikeBrush);
}
