// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

#include "Character/StudentCharacter.h"
#include "Character/ProfessorCharacter.h"

ANAPlayerController::ANAPlayerController()
{
}

void ANAPlayerController::BeginPlay()
{
	Super::BeginPlay();

	NAPlayerCharacter = CastChecked<ANAPlayerCharacter>(GetPawn());
	SetInputMappingContext();
}

void ANAPlayerController::SetInputMappingContext()
{
	if (!IsLocalController())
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

	Subsystem->AddMappingContext(MoveMappingContext, 0);
	Subsystem->AddMappingContext(LookMappingContext, 0);

	if (Cast<AStudentCharacter>(NAPlayerCharacter)) // 학생인 경우 학생 관련 IMC 추가
	{
		Subsystem->AddMappingContext(StudentInteractionMappingContext, 0);
		Subsystem->AddMappingContext(StudentMiniGameMappingContext, 0);
	}
	else // 교수인 경우 교수 관련 IMC 추가
	{
		Subsystem->AddMappingContext(ProfessorMappingContext, 0);
	}
}
