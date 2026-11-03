// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

ANAPlayerController::ANAPlayerController()
{
}

void ANAPlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMappingContext();
}

void ANAPlayerController::SetInputMappingContext()
{
	if (!IsLocalController() || !InputMappingContext)
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!IsValid(Subsystem))
	{
		return;
	}

	Subsystem->AddMappingContext(InputMappingContext, 0);
}
