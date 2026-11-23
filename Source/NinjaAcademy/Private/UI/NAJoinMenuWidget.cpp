// Copyright OneBee Studios. All rights reserved.

#include "UI/NAJoinMenuWidget.h"

#include "Components/EditableTextBox.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Core/NARoomCodeRule.h"
#include "Engine/LocalPlayer.h"
#include "UI/Common/NAButton.h"
#include "UI/NAUIManagerSubsystem.h"

// UI 초기화 및 버튼 바인딩
void UNAJoinMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (ETB_InviteCode)
	{
		ETB_InviteCode->OnTextChanged.AddDynamic(
			this, &UNAJoinMenuWidget::HandleInviteCodeChanged);
	}

	if (Btn_JoinGame)
	{
		Btn_JoinGame->OnClicked.AddDynamic(
			this, &UNAJoinMenuWidget::HandleJoinGameClicked);
	}

	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddDynamic(
			this, &UNAJoinMenuWidget::HandleBackClicked);
	}
}

// 초대 코드 입력 변경
void UNAJoinMenuWidget::HandleInviteCodeChanged(const FText& Text)
{
	const FString Input = Text.ToString();
	const FString Sanitized = NARoomCodeRule::Sanitize(Input);

	// 이미 규칙에 맞는 입력이면 변경 멈춤
	if (Sanitized.Equals(Input, ESearchCase::CaseSensitive))
	{
		return;
	}

	// 규칙에 맞춰 수정한 방 코드로 변경
	ETB_InviteCode->SetText(FText::FromString(Sanitized));
}

// 게임 참가 버튼 클릭
void UNAJoinMenuWidget::HandleJoinGameClicked()
{
	if (!IsValid(ETB_InviteCode))
	{
		return;
	}

	// 입력한 초대 코드 가져오기
	const FString InviteCode = NARoomCodeRule::Sanitize(ETB_InviteCode->GetText().ToString());

	// 방 코드 규칙에 맞는지 확인
	if (NARoomCodeRule::IsValidCode(InviteCode) == false)
	{
		return;
	}

	// 방 코드를 통해 입장 시도
	if (UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>())
	{
		NAAdvancedFriendsGameInstance->JoinGameSessionByRoomCode(InviteCode);
	}
}

// JOIN 팝업 닫기
void UNAJoinMenuWidget::HandleBackClicked()
{
	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager =
		LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();

	if (IsValid(UIManager))
	{
		UIManager->ClosePopup();
	}
}
