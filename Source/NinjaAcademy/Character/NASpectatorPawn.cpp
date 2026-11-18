// Copyright OneBee Studios. All rights reserved.

#include "Character/NASpectatorPawn.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Core/NAPlayerController.h"
#include "Manager/PlayerEventManager.h"
#include "UI/NAUIManagerSubsystem.h"

ANASpectatorPawn::ANASpectatorPawn()
{
	bAddDefaultMovementBindings = false;
}

void ANASpectatorPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(ExitAction, ETriggerEvent::Started, this, &ANASpectatorPawn::HandleExitInput);
		EnhancedInput->BindAction(ToggleKeyGuideAction, ETriggerEvent::Started, this, &ANASpectatorPawn::HandleToggleKeyGuideInput);
		EnhancedInput->BindAction(PrevViewTargetAction, ETriggerEvent::Started, this, &ANASpectatorPawn::HandlePrevViewTargetInput);
		EnhancedInput->BindAction(NextViewTargetAction, ETriggerEvent::Started, this, &ANASpectatorPawn::HandleNextViewTargetInput);
	}
}

void ANASpectatorPawn::HandleExitInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();
	if (!IsValid(UIManager))
	{
		return;
	}

	UIManager->ShowEscMenu();
}

void ANASpectatorPawn::HandleToggleKeyGuideInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UPlayerEventManager* PlayerEventManager = LocalPlayer->GetSubsystem<UPlayerEventManager>();
	if (!IsValid(PlayerEventManager))
	{
		return;
	}

	PlayerEventManager->ToggleKeyGuide();
}

void ANASpectatorPawn::HandlePrevViewTargetInput(const FInputActionValue& InValue)
{
	if (ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController()))
	{
		NAPC->ServerSwitchSpectateTarget(-1);
	}
}

void ANASpectatorPawn::HandleNextViewTargetInput(const FInputActionValue& InValue)
{
	if (ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController()))
	{
		NAPC->ServerSwitchSpectateTarget(1);
	}
}
