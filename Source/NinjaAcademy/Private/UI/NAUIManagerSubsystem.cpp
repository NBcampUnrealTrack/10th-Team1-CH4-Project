// Copyright OneBee Studios. All rights reserved.

#include "UI/NAUIManagerSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"

	// 새로운 화면 표시
	UUserWidget*
	UNAUIManagerSubsystem::ShowScreen(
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

	// 아래는 적용 프로세스에 대한 주석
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

// 새로운 HUD 표시
UUserWidget* UNAUIManagerSubsystem::ShowHUD(
	TSubclassOf<UUserWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return nullptr;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		return nullptr;
	}

	UUserWidget* NewHUD =
		CreateWidget<UUserWidget>(PC, WidgetClass);

	if (!IsValid(NewHUD))
	{
		return nullptr;
	}

	if (!NewHUD->AddToPlayerScreen(0)) // Z-order
	{
		return nullptr;
	}

	if (IsValid(CurrentHUD))
	{
		CurrentHUD->RemoveFromParent();
	}

	CurrentHUD = NewHUD;

	return CurrentHUD.Get();
}

// 현재 HUD 숨기기
void UNAUIManagerSubsystem::HideHUD()
{
	if (IsValid(CurrentHUD))
	{
		CurrentHUD->RemoveFromParent();
	}

	CurrentHUD = nullptr;
}

// 커맨드 입력 UI 표시
UUserWidget* UNAUIManagerSubsystem::ShowCommandInput(
	TSubclassOf<UUserWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return nullptr;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		return nullptr;
	}

	UUserWidget* NewCommandInput =
		CreateWidget<UUserWidget>(PC, WidgetClass);

	if (!IsValid(NewCommandInput))
	{
		return nullptr;
	}

	// HUD보다 앞에 표시
	if (!NewCommandInput->AddToPlayerScreen(1))
	{
		return nullptr;
	}

	// 기존 커맨드창 제거
	if (IsValid(CurrentCommandInput))
	{
		CurrentCommandInput->RemoveFromParent();
	}

	// 새 커맨드창 저장
	CurrentCommandInput = NewCommandInput;

	return CurrentCommandInput.Get();
}

// 커맨드 입력칭 숨기기
void UNAUIManagerSubsystem::HideCommandInput()
{
	if (IsValid(CurrentCommandInput))
	{
		CurrentCommandInput->RemoveFromParent();
	}

	CurrentCommandInput = nullptr;
}
