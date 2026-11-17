// Copyright OneBee Studios. All rights reserved.

#include "UI/NASpectatorPanelWidget.h"

#include "Components/TextBlock.h"
#include "UI/Common/NAButton.h"

void UNASpectatorPanelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Btn_Previous->OnClicked.AddDynamic(this, &ThisClass::HandlePreviousClicked);
	Btn_Next->OnClicked.AddDynamic(this, &ThisClass::HandleNextClicked);
	ClearSpectatorTarget();
}

void UNASpectatorPanelWidget::SetSpectatorTarget(const FText& UserName, const FText& Role, bool bCanSwitchTarget)
{
	Txt_UserName->SetText(UserName);
	Txt_Role->SetText(Role);
	Btn_Previous->SetIsEnabled(bCanSwitchTarget);
	Btn_Next->SetIsEnabled(bCanSwitchTarget);
}

void UNASpectatorPanelWidget::SetEnableSwitchButton(const bool bCanSwitchTarget)
{
	Btn_Previous->SetIsEnabled(bCanSwitchTarget);
	Btn_Next->SetIsEnabled(bCanSwitchTarget);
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
