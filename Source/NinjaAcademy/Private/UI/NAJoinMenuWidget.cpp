// Copyright OneBee Studios. All rights reserved.

#include "UI/NAJoinMenuWidget.h"

#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Engine/LocalPlayer.h"
#include "UI/NAUIManagerSubsystem.h"

	// UI 초기화 및 버튼 바인딩
	void
	UNAJoinMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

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

// 게임 참가 버튼 클릭
void UNAJoinMenuWidget::HandleJoinGameClicked()
{
	if (!IsValid(ETB_InviteCode))
	{
		return;
	}

	// 입력한 초대 코드 가져오기
	const FString InviteCode =
		ETB_InviteCode->GetText().ToString().TrimStartAndEnd();

	// 초대 코드가 비어 있는지 확인
	if (InviteCode.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Invite Code is empty"));
		return;
	}

	// 실제 세션 참가 요청은 UI Event Manager와 연결 예정
	UE_LOG(LogTemp, Log, TEXT("Join Game Requested"));
}

// 뒤로 가기 버튼 클릭
void UNAJoinMenuWidget::HandleBackClicked()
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
