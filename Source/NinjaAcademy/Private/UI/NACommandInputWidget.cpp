// Copyright OneBee Studios. All rights reserved.


#include "UI/NACommandInputWidget.h"

#include "UI/MiniGameCommandSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "NinjaAcademy.h"


void UNACommandInputWidget::SetCommandSequence(const TArray<EMiniGameCommand>& Commands, float InMiniGameDuration)
{
	InitializeCommandContainer(Commands.Num(), InMiniGameDuration);

	for (int32 KeyIndex = 0; KeyIndex < Commands.Num(); ++KeyIndex)
	{
		CommandSlots[KeyIndex]->SetCommand(Commands[KeyIndex]);
	}
}

void UNACommandInputWidget::PopFrontCommand()
{
	if (CommandSlots.Num() > 0)
	{
		CommandSlots[0]->RemoveFromParent();
		CommandSlots.RemoveAt(0);
	}
	if (CommandSlots.Num() > 0)
	{
		CommandSlots[0]->SetState(EMiniGameCommandSlotState::Current);
	}
}

void UNACommandInputWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 제한시간이 없으면 남은 시간 바를 쓰지 않는다.
	if (TimerDuration <= 0.f)
	{
		return;
	}

	const float RemainingRatio = GetWorld()->GetTimerManager().GetTimerRemaining(RemainingTimeBarHandle) / TimerDuration;
	ProgressBar_RemainingTime->SetPercent(RemainingRatio);
	ProgressBar_RemainingTime->SetFillColorAndOpacity(GetTimeBarColor(RemainingRatio));
}

void UNACommandInputWidget::InitializeCommandContainer(int32 CommandLength, float InMiniGameDuration)
{
	ClearContainer();

	for (int32 i = 0; i < CommandLength; ++i)
	{
		UMiniGameCommandSlot* CommandSlot = CreateWidget<UMiniGameCommandSlot>(GetOwningPlayer(), MiniGameCommandSlotClass);
		UHorizontalBoxSlot* NewSlot = HorizontalBox_CommandContainer->AddChildToHorizontalBox(CommandSlot);
		NewSlot->SetPadding(FMargin(0.f, 0.f, CommandSlotSpacing, 0.f));
		NewSlot->SetHorizontalAlignment(HAlign_Fill);
		NewSlot->SetVerticalAlignment(VAlign_Center);
		CommandSlots.Add(CommandSlot);

		CommandSlot->SetState(i == 0 ? EMiniGameCommandSlotState::Current : EMiniGameCommandSlotState::Waiting);
	}

	TimerDuration = InMiniGameDuration;
	GetWorld()->GetTimerManager().ClearTimer(RemainingTimeBarHandle);

	// 제한시간이 없으면(로비) 남은 시간 바를 숨긴다.
	if (TimerDuration <= 0.f)
	{
		ProgressBar_RemainingTime->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(RemainingTimeBarHandle, TimerDuration, false);
}

void UNACommandInputWidget::ClearContainer()
{
	HorizontalBox_CommandContainer->ClearChildren();
	CommandSlots.Reset();
}

FLinearColor UNACommandInputWidget::GetTimeBarColor(float RemainingRatio) const
{
	if (RemainingRatio <= DangerTimeRatio)
	{
		return DangerTimeColor;
	}
	if (RemainingRatio < WarningTimeRatio)
	{
		return WarningTimeColor;
	}
	return SafeTimeColor;
}
