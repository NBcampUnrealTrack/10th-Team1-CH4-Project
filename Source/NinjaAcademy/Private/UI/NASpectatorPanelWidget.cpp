// Copyright OneBee Studios. All rights reserved.

#include "UI/NASpectatorPanelWidget.h"

#include "Components/TextBlock.h"
#include "Data/Enum/RoleType.h"
#include "UI/Common/NAButton.h"
#include "UI/Common/NAPanel.h"

void UNASpectatorPanelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Btn_Previous->OnClicked.AddDynamic(this, &ThisClass::HandlePreviousClicked);
	Btn_Next->OnClicked.AddDynamic(this, &ThisClass::HandleNextClicked);
	ClearSpectatorTarget();
}

void UNASpectatorPanelWidget::SetSpectatorTarget(const FText& UserName, ERoleType Role, bool bCanSwitchTarget)
{
	Txt_UserName->SetText(UserName);
	ApplyRoleStyle(Role);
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
	Txt_UserName->SetText(NSLOCTEXT("NASpectatorPanel", "NoTarget", "관전할 대상이 없습니다"));
	Txt_Role->SetText(FText::GetEmpty());
	Btn_Previous->SetIsEnabled(false);
	Btn_Next->SetIsEnabled(false);
}

void UNASpectatorPanelWidget::ApplyRoleStyle(ERoleType Role)
{
	const bool bIsProfessor = Role == ERoleType::Professor;

	Txt_Role->SetText(bIsProfessor ? ProfessorRoleText : StudentRoleText);
	Txt_Role->SetColorAndOpacity(FSlateColor(bIsProfessor ? ProfessorRoleTextColor : StudentRoleTextColor));

	if (NAPanel_Role)
	{
		NAPanel_Role->SetFillColor(bIsProfessor ? ProfessorRolePanelColor : StudentRolePanelColor);
	}
}

void UNASpectatorPanelWidget::HandlePreviousClicked()
{
	OnPreviousRequested.Broadcast();
}

void UNASpectatorPanelWidget::HandleNextClicked()
{
	OnNextRequested.Broadcast();
}
