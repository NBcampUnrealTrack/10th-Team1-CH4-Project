// Copyright OneBee Studios. All rights reserved.


#include "UI/NAUIManagerSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"

// 새로운 화면 표시
UUserWidget* UNAUIManagerSubsystem::ShowScreen(
	TSubclassOf<UUserWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("UI WidgetClass is null"));
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!LocalPlayer)
	{
		return nullptr;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("UI PlayerController is invalid"));
		return nullptr;
	}

	UUserWidget* NewScreen =
		CreateWidget<UUserWidget>(PC, WidgetClass);

	if (!IsValid(NewScreen))
	{
		return nullptr;
	}

	// 새 위젯을 먼저 표시하고 성공 여부 확인
	if (!NewScreen->AddToPlayerScreen())
	{
		return nullptr;
	}

	// 기존 화면 제거
	if (IsValid(CurrentScreen))
	{
		CurrentScreen->RemoveFromParent();
	}

	// 새 화면 저장
	CurrentScreen = NewScreen;

    // UI 전용 입력 모드
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(NewScreen->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(
		EMouseLockMode::DoNotLock);

	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;

	UE_LOG(LogTemp, Log, TEXT("UI Screen Changed"));

	return CurrentScreen.Get();
}

// 현재 화면 닫기
void UNAUIManagerSubsystem::CloseCurrentScreen()
{
	if (IsValid(CurrentScreen))
	{
		CurrentScreen->RemoveFromParent();
	}

	CurrentScreen = nullptr;

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	APlayerController* PC = LocalPlayer
								? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld())
								: nullptr;

	if (IsValid(PC))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

// 현재 화면 가져오기
UUserWidget* UNAUIManagerSubsystem::GetCurrentScreen() const
{
	return CurrentScreen.Get();
}

