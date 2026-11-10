// Copyright OneBee Studios. All rights reserved.

#include "UI/NASpectatorPanelWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UNASpectatorPanelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	BTN_Previous->OnClicked.AddDynamic(this, &ThisClass::HandlePreviousClicked);
	BTN_Next->OnClicked.AddDynamic(this, &ThisClass::HandleNextClicked);
	ClearSpectatorTarget();
}

void UNASpectatorPanelWidget::SetSpectatorTarget(const FText& UserName, const FText& Role, bool bCanSwitchTarget)
{
	TXT_UserName->SetText(UserName);
	TXT_Role->SetText(Role);
	BTN_Previous->SetIsEnabled(bCanSwitchTarget);
	BTN_Next->SetIsEnabled(bCanSwitchTarget);
}

void UNASpectatorPanelWidget::SetEnableSwitchButton(const bool bCanSwitchTarget)
{
	BTN_Previous->SetIsEnabled(bCanSwitchTarget);
	BTN_Next->SetIsEnabled(bCanSwitchTarget);
}

void UNASpectatorPanelWidget::ClearSpectatorTarget()
{
	SetSpectatorTarget(NSLOCTEXT("NASpectatorPanel", "NoTarget", "관전할 대상이 없습니다"), FText::GetEmpty(), false);
}

void UNASpectatorPanelWidget::HandlePreviousClicked()
{
	OnPreviousRequested.Broadcast();
}

void UNASpectatorPanelWidget::HandleNextClicked()
{
	OnNextRequested.Broadcast();
}
