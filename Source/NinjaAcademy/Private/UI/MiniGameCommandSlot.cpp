// Copyright OneBee Studios. All rights reserved.


#include "UI/MiniGameCommandSlot.h"

#include "Components/TextBlock.h"

void UMiniGameCommandSlot::SetCommandText(const FText& InText)
{
	if (TextBlock_Command)
	{
		TextBlock_Command->SetText(InText);
	}
}
