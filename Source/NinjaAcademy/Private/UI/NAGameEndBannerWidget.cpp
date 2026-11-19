// Copyright OneBee Studios. All rights reserved.

#include "UI/NAGameEndBannerWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/WidgetSwitcher.h"
#include "Data/Enum/GameEndReason.h"

void UNAGameEndBannerWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Anim_Intro)
	{
		PlayAnimation(Anim_Intro);
	}
}

void UNAGameEndBannerWidget::SetGameEndReason(EGameEndReason Reason)
{
	if (UWidget* ReasonPanel = GetReasonPanel(Reason))
	{
		WS_ReasonPanels->SetActiveWidget(ReasonPanel);
	}
}

UWidget* UNAGameEndBannerWidget::GetReasonPanel(EGameEndReason Reason) const
{
	switch (Reason)
	{
	case EGameEndReason::TimerExpired:
		return ReasonPanel_TimerExpired;
	case EGameEndReason::AllStudentsEliminated:
		return ReasonPanel_AllStudentsEliminated;
	case EGameEndReason::AllProfessorsEliminated:
		return ReasonPanel_AllProfessorsEliminated;
	default:
		return nullptr;
	}
}
