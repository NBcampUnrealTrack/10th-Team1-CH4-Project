// Copyright OneBee Studios. All rights reserved.

#include "UI/NAEscMenuWidget.h"

#include "InputCoreTypes.h"

#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/Common/NAButton.h"
#include "UI/NAUIManagerSubsystem.h"

void UNAEscMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true);
	NABtn_Resume->OnClicked.AddDynamic(this, &ThisClass::HandleResumeClicked);
	NABtn_Settings->OnClicked.AddDynamic(this, &ThisClass::HandleSettingsClicked);
	NABtn_MainMenu->OnClicked.AddDynamic(this, &ThisClass::HandleMainMenuClicked);
	NABtn_Quit->OnClicked.AddDynamic(this, &ThisClass::HandleQuitClicked);
}

FReply UNAEscMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (!InKeyEvent.IsRepeat())
		{
			HandleResumeClicked();
		}
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UNAEscMenuWidget::HandleResumeClicked()
{
	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>())
		{
			UIManager->ClosePopup();
		}
	}
}

void UNAEscMenuWidget::HandleSettingsClicked()
{
	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>())
		{
			UIManager->ShowSettingsMenu();
		}
	}
}

void UNAEscMenuWidget::HandleMainMenuClicked()
{
	if (UNAAdvancedFriendsGameInstance* GameInstance = Cast<UNAAdvancedFriendsGameInstance>(GetGameInstance()))
	{
		GameInstance->LeaveGameSession();
	}
}

void UNAEscMenuWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
