// Copyright OneBee Studios. All rights reserved.

#include "UI/NAHostMenuWidget.h"

#include "Components/TextBlock.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Manager/GameSettingManager.h"
#include "UI/Common/NAButton.h"
#include "UI/NAUIManagerSubsystem.h"

void UNAHostMenuWidget::NativeOnInitialized() // UI 초기화 및 버튼 바인딩 함수
{
	Super::NativeOnInitialized();

	// 공개 / 비공개 중 선택되지 않은 쪽은 비활성화된 것처럼 보이게 한다. (클릭은 가능)
	if (Btn_Public)
	{
		Btn_Public->SetLookDisabledWhenDeselected(true);
		Btn_Public->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandlePublicClicked);
	}

	if (Btn_Private)
	{
		Btn_Private->SetLookDisabledWhenDeselected(true);
		Btn_Private->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandlePrivateClicked);
	}

	if (Btn_IncreaseMaxPlayers)
	{
		Btn_IncreaseMaxPlayers->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleIncreaseMaxPlayersClicked);
	}

	if (Btn_DecreaseMaxPlayers)
	{
		Btn_DecreaseMaxPlayers->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleDecreaseMaxPlayersClicked);
	}

	if (Btn_IncreaseProfessorCount)
	{
		Btn_IncreaseProfessorCount->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleIncreaseProfessorCountClicked);
	}

	if (Btn_DecreaseProfessorCount)
	{
		Btn_DecreaseProfessorCount->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleDecreaseProfessorCountClicked);
	}

	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleBackClicked);
	}

	if (Btn_CreateGame)
	{
		Btn_CreateGame->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleCreateGameClicked);
	}

	UpdateVisibilityButtons();

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::HandlePublicClicked() // 퍼블릭 버튼 클릭
{
	// 이미 선택된 버튼을 다시 누르면 아무것도 하지 않는다.
	if (bIsPublic)
	{
		return;
	}

	bIsPublic = true;
	UpdateVisibilityButtons();

	UE_LOG(LogTemp, Log, TEXT("Room: Public"));
}

void UNAHostMenuWidget::HandlePrivateClicked() // 프라이베잇 버튼 클릭
{
	if (!bIsPublic)
	{
		return;
	}

	bIsPublic = false;
	UpdateVisibilityButtons();

	UE_LOG(LogTemp, Log, TEXT("Room: Private"));
}

void UNAHostMenuWidget::UpdateVisibilityButtons() // 선택된 버튼만 눌린 상태로 유지하는 함수
{
	if (Btn_Public)
	{
		Btn_Public->SetSelected(bIsPublic);
	}

	if (Btn_Private)
	{
		Btn_Private->SetSelected(!bIsPublic);
	}
}

void UNAHostMenuWidget::HandleIncreaseMaxPlayersClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetMaxPlayerCount(GameSettingManager->GetMaxPlayerCount() + 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::HandleDecreaseMaxPlayersClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetMaxPlayerCount(GameSettingManager->GetMaxPlayerCount() - 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::UpdatedMaxPlayersTextBlock()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	const int32 MaxPlayerCount = GameSettingManager->GetMaxPlayerCount();

	Txt_MaxPlayers->SetText(FText::AsNumber(MaxPlayerCount));
}

void UNAHostMenuWidget::HandleIncreaseProfessorCountClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetTargetProfessorCount(GameSettingManager->GetTargetProfessorCount() + 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::HandleDecreaseProfessorCountClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetTargetProfessorCount(GameSettingManager->GetTargetProfessorCount() - 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::UpdatedProfessorCountTextBlock()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	const int32 TargetProfessorCount = GameSettingManager->GetTargetProfessorCount();

	Txt_ProfessorCount->SetText(FText::AsNumber(TargetProfessorCount));
}

void UNAHostMenuWidget::RefreshPlayerCountSettings()
{
	UpdatedMaxPlayersTextBlock();
	UpdatedProfessorCountTextBlock();
	UpdatePlayerCountButtons();
}

void UNAHostMenuWidget::UpdatePlayerCountButtons()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	const int32 MaxPlayerCount = GameSettingManager->GetMaxPlayerCount();
	const int32 TargetProfessorCount = GameSettingManager->GetTargetProfessorCount();

	// 최대 인원 수와 교수 수는 서로의 제약에 영향을 주므로 4개 버튼을 함께 갱신
	if (Btn_IncreaseMaxPlayers)
	{
		Btn_IncreaseMaxPlayers->SetIsEnabled(GameSettingManager->CanSetMaxPlayerCount(MaxPlayerCount + 1));
	}

	if (Btn_DecreaseMaxPlayers)
	{
		Btn_DecreaseMaxPlayers->SetIsEnabled(GameSettingManager->CanSetMaxPlayerCount(MaxPlayerCount - 1));
	}

	if (Btn_IncreaseProfessorCount)
	{
		Btn_IncreaseProfessorCount->SetIsEnabled(GameSettingManager->CanSetTargetProfessorCount(TargetProfessorCount + 1));
	}

	if (Btn_DecreaseProfessorCount)
	{
		Btn_DecreaseProfessorCount->SetIsEnabled(GameSettingManager->CanSetTargetProfessorCount(TargetProfessorCount - 1));
	}
}

// BACK 버튼 클릭
void UNAHostMenuWidget::HandleBackClicked()
{
	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager =
		LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();

	if (IsValid(UIManager) && MainMenuClass)
	{
		UIManager->ShowScreen(MainMenuClass);
	}
}

// 세션 생성 버튼 클릭
void UNAHostMenuWidget::HandleCreateGameClicked()
{
	UE_LOG(LogTemp, Log, TEXT("Create Game Requested: %s"),
		   bIsPublic ? TEXT("Public") : TEXT("Private"));

	if (UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>())
	{
		UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

		const int32 MaxPlayerCount = GameSettingManager->GetMaxPlayerCount();

		NAAdvancedFriendsGameInstance->CreateGameSession(MaxPlayerCount, !bIsPublic);
	}
}
