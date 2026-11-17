// Copyright OneBee Studios. All rights reserved.

#include "UI/MiniGameCommandSlot.h"

#include "Components/Image.h"
#include "UI/Common/NAPanel.h"

void UMiniGameCommandSlot::NativePreConstruct()
{
	Super::NativePreConstruct();

	ApplyState();
}

void UMiniGameCommandSlot::SetCommand(EMiniGameCommand InCommand)
{
	if (!Img_Command)
	{
		return;
	}

	// 이미지가 지정되지 않은 커맨드는 엉뚱한 이미지가 보이지 않도록 숨긴다.
	const FMiniGameCommandIcon* Icon = CommandIcons.Find(InCommand);
	if (!Icon || !Icon->Resource)
	{
		Img_Command->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	Img_Command->SetBrushResourceObject(Icon->Resource);
	Img_Command->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UMiniGameCommandSlot::SetState(EMiniGameCommandSlotState InState)
{
	State = InState;
	ApplyState();
}

void UMiniGameCommandSlot::ApplyState()
{
	if (NAPanel_Slot)
	{
		NAPanel_Slot->SetFillColor(State == EMiniGameCommandSlotState::Current ? CurrentColor : WaitingColor);
	}
}
