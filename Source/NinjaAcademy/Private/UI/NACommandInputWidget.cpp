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
		FText KeyText;

		switch (Commands[KeyIndex])
		{
		case EMiniGameCommand::ArrowUp:
			KeyText = FText::AsCultureInvariant(TEXT("\u2191"));
			break;
		case EMiniGameCommand::ArrowDown:
			KeyText = FText::AsCultureInvariant(TEXT("\u2193"));
			break;
		case EMiniGameCommand::ArrowLeft:
			KeyText = FText::AsCultureInvariant(TEXT("\u2190"));
			break;
		case EMiniGameCommand::ArrowRight:
			KeyText = FText::AsCultureInvariant(TEXT("\u2192"));
			break;
		}

		CommandSlots[KeyIndex]->SetCommandText(KeyText);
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
		CommandSlots[0]->SetBorderColor(HeadCommandColor);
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

	ProgressBar_RemainingTime->SetPercent(GetWorld()->GetTimerManager().GetTimerRemaining(RemainingTimeBarHandle) / TimerDuration);
}

void UNACommandInputWidget::InitializeCommandContainer(int32 CommandLength, float InMiniGameDuration)
{
	ClearContainer();

	for (int32 i = 0; i < CommandLength; ++i)
	{
		UMiniGameCommandSlot* CommandSlot = CreateWidget<UMiniGameCommandSlot>(GetOwningPlayer(), MiniGameCommandSlotClass);
		UHorizontalBoxSlot* NewSlot = HorizontalBox_CommandContainer->AddChildToHorizontalBox(CommandSlot);
		NewSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		NewSlot->SetHorizontalAlignment(HAlign_Fill);
		NewSlot->SetVerticalAlignment(VAlign_Center);
		CommandSlots.Add(CommandSlot);

		if (i == 0)
		{
			CommandSlot->SetBorderColor(HeadCommandColor);
		}
		else
		{
			CommandSlot->SetBorderColor(NormalCommandColor);
		}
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
