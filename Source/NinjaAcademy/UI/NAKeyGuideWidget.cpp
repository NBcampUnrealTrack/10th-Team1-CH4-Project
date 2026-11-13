// Copyright OneBee Studios. All rights reserved.

#include "UI/NAKeyGuideWidget.h"

#include "UI/NAUIManagerSubsystem.h"

void UNAKeyGuideWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULocalPlayer* LocalPlayer = GameInstance->GetFirstGamePlayer())
		{
			if (UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>())
			{
				HandleToggled(UIManager->IsKeyGuideExpanded());
				UIManager->OnKeyGuideToggled.AddUObject(this, &ThisClass::HandleToggled);
			}
		}
	}
}

void UNAKeyGuideWidget::NativeDestruct()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULocalPlayer* LocalPlayer = GameInstance->GetFirstGamePlayer())
		{
			if (UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>())
			{
				UIManager->OnKeyGuideToggled.RemoveAll(this);
			}
		}
	}

	Super::NativeDestruct();
}

void UNAKeyGuideWidget::HandleToggled(bool bExpanded)
{
	SetVisibility(bExpanded == true
					  ? ESlateVisibility::Visible
					  : ESlateVisibility::Hidden);
}
