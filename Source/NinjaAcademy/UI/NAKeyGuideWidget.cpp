// Copyright OneBee Studios. All rights reserved.

#include "UI/NAKeyGuideWidget.h"

#include "Manager/PlayerEventManager.h"
#include "UI/NAUIManagerSubsystem.h"

void UNAKeyGuideWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwningPlayer()))
	{
		HandleToggled(PlayerEventManager->IsKeyGuideExpanded());
		PlayerEventManager->OnKeyGuideToggled.AddUObject(this, &ThisClass::HandleToggled);
	}
}

void UNAKeyGuideWidget::NativeDestruct()
{
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwningPlayer()))
	{
		PlayerEventManager->OnKeyGuideToggled.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UNAKeyGuideWidget::HandleToggled(bool bExpanded)
{
	SetVisibility(bExpanded == true
					  ? ESlateVisibility::Visible
					  : ESlateVisibility::Hidden);
}
