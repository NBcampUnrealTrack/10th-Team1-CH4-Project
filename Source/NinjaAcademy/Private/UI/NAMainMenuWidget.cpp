// Copyright OneBee Studios. All rights reserved.
#include "UI/NAMainMenuWidget.h"

#include "UI/NAUIManagerSubsystem.h"
#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Manager/SaveManager.h"
#include "Save/NASaveGame.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/KismetSystemLibrary.h"

void UNAMainMenuWidget::NativeOnInitialized() // UI 초기화 함수
{
	Super::NativeOnInitialized();
	BindNicknameInput();
	// 하단 메뉴(호스트, 파인드, 조인) 바인딩
	if (Btn_Host)
	{
		Btn_Host->OnClicked.AddDynamic(
			this,
			&UNAMainMenuWidget::HandleHostClicked);
	}

if (Btn_Find)
	{
		Btn_Find->OnClicked.AddDynamic(
			this, &UNAMainMenuWidget::HandleFindClicked);
	}

	if (Btn_Join)
	{
		Btn_Join->OnClicked.AddDynamic(
			this, &UNAMainMenuWidget::HandleJoinClicked);
	}

	// 상단 메뉴(종료, 설정, 크레딧) 바인딩
	if (Btn_Quit)
	{
		Btn_Quit->OnClicked.AddDynamic(
			this, &UNAMainMenuWidget::HandleQuitClicked);
	}

	if (Btn_Settings)
	{
		Btn_Settings->OnClicked.AddDynamic(
			this, &UNAMainMenuWidget::HandleSettingsClicked);
	}

	if (Btn_Credits)
	{
		Btn_Credits->OnClicked.AddDynamic(
			this, &UNAMainMenuWidget::HandleCreditsClicked);
	}
}

void UNAMainMenuWidget::BindNicknameInput()
{
	NicknameInput = Cast<UEditableText>(GetWidgetFromName(TEXT("ETB_PlayerName")));
	if (!NicknameInput)
	{
		return;
	}

	NicknameInput->OnTextCommitted.AddDynamic(this, &ThisClass::HandleNicknameCommitted);
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		const USaveManager* SaveManager = GameInstance->GetSubsystem<USaveManager>();
		if (const UNASaveGame* SaveGame = SaveManager ? SaveManager->GetSaveGame() : nullptr)
		{
			NicknameInput->SetText(FText::FromString(SaveGame->PlayerData.Nickname));
		}
	}
}

void UNAMainMenuWidget::HandleNicknameCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter && CommitMethod != ETextCommit::OnUserMovedFocus)
	{
		return;
	}

	const FString Nickname = Text.ToString().TrimStartAndEnd();
	if (Nickname.IsEmpty())
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	USaveManager* SaveManager = GameInstance ? GameInstance->GetSubsystem<USaveManager>() : nullptr;
	if (!SaveManager || !SaveManager->SaveNickname(Nickname))
	{
		return;
	}

	NicknameInput->SetText(FText::FromString(Nickname));

	APlayerController* Controller = GetOwningPlayer();
	if (ANAPlayerState* State = Controller ? Controller->GetPlayerState<ANAPlayerState>() : nullptr)
	{
		State->SetPlayerNickname(Nickname);
	}
}

// HOST 버튼
void UNAMainMenuWidget::HandleHostClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("HOST Clicked"));

	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager =
		LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();

	if (IsValid(UIManager) && HostMenuClass)
	{
		UIManager->ShowScreen(HostMenuClass);
	}
}

// FIND 버튼
void UNAMainMenuWidget::HandleFindClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("FIND Clicked"));
}

// JOIN 버튼
void UNAMainMenuWidget::HandleJoinClicked()
{
	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager =
		LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();

	if (IsValid(UIManager) && JoinPopupClass)
	{
		UIManager->ShowPopup(JoinPopupClass);
	}
}

// QUIT 버튼
void UNAMainMenuWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

// SETTINGS 버튼
void UNAMainMenuWidget::HandleSettingsClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("SETTINGS Clicked"));
}

// CREDITS 버튼
void UNAMainMenuWidget::HandleCreditsClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("CREDITS Clicked"));
}

