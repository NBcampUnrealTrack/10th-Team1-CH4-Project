// Copyright OneBee Studios. All rights reserved.


#include "UI/MiniGameCommandSlot.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"

void UMiniGameCommandSlot::SetCommandText(const FText& InText)
{
	if (TextBlock_Command)
	{
		TextBlock_Command->SetText(InText);
	}
}

void UMiniGameCommandSlot::SetBorderColor(const FLinearColor& InColor)
{
	if (Border_Wrapper)
	{
		Border_Wrapper->SetBrushColor(InColor);
	}
}
