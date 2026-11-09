// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "Manager/SaveManager.h"
#include "Save/NASaveGame.h"

ANAPlayerController::ANAPlayerController()
{
}

void ANAPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameOnly GameModeInput;
	SetInputMode(GameModeInput);

	SetInputMappingContext();
}

void ANAPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
	InitializeNickname();
}

void ANAPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	InitializeNickname();
}

void ANAPlayerController::InitializeNickname()
{
	if (!GetLocalPlayer())
	{
		return;
	}

	ANAPlayerState* State = GetPlayerState<ANAPlayerState>();
	UGameInstance* GameInstance = GetGameInstance();
	if (!State || !GameInstance)
	{
		return;
	}

	const USaveManager* SaveManager = GameInstance->GetSubsystem<USaveManager>();
	const UNASaveGame* SaveGame = SaveManager ? SaveManager->GetSaveGame() : nullptr;
	if (SaveGame && !SaveGame->PlayerData.Nickname.IsEmpty() &&
		SaveGame->PlayerData.Nickname != State->GetNickname())
	{
		State->SetPlayerNickname(SaveGame->PlayerData.Nickname);
	}
}

void ANAPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// NAPlayerCharacter = CastChecked<ANAPlayerCharacter>(InPawn);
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
	Subsystem->AddMappingContext(AdditionalMappingContext, 0);

	NAPlayerCharacter = Cast<ANAPlayerCharacter>(GetPawn());

	if (Cast<AStudentCharacter>(NAPlayerCharacter)) // 학생인 경우 학생 관련 IMC 추가
	{
		Subsystem->AddMappingContext(StudentInteractionMappingContext, 0);
		// 미니게임 IMC는 미니게임 시작 시 추가되므로 여기서는 추가하지 않음
	}
	else // 교수인 경우 교수 관련 IMC 추가
	{
		Subsystem->AddMappingContext(ProfessorMappingContext, 0);
	}
}

void ANAPlayerController::AddAnimalMappingContext()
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

	NAPlayerCharacter = Cast<ANAPlayerCharacter>(GetPawn());

	if (Cast<AStudentCharacter>(NAPlayerCharacter))
	{
		Subsystem->AddMappingContext(AnimalMappingContext, 0);
	}
}

void ANAPlayerController::RemoveAnimalMappingContext()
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

	NAPlayerCharacter = Cast<ANAPlayerCharacter>(GetPawn());

	if (Cast<AStudentCharacter>(NAPlayerCharacter))
	{
		Subsystem->RemoveMappingContext(AnimalMappingContext);
	}
}
