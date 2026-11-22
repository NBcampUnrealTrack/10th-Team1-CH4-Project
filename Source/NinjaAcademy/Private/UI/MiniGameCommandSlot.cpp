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
	Command = InCommand;
	ApplyState();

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
	const bool bIsCurrent = State == EMiniGameCommandSlotState::Current;

	// 바탕은 방향 색을 쓰고, 대기 중이면 채도와 밝기를 낮춰 비활성화된 느낌을 준다.
	const FLinearColor* CommandColor = CommandColors.Find(Command);
	if (NAPanel_Slot && CommandColor)
	{
		FLinearColor FillColor = *CommandColor;
		if (!bIsCurrent)
		{
			FillColor = CommandColor->Desaturate(WaitingDesaturation) * WaitingBrightness;
			FillColor.A = CommandColor->A;
		}
		NAPanel_Slot->SetFillColor(FillColor);
	}

	if (Img_Command)
	{
		Img_Command->SetColorAndOpacity(bIsCurrent ? CurrentIconColor : WaitingIconColor);
	}
}
