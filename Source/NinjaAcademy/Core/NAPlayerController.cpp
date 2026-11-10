// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerController.h"

#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerState.h"
#include "Manager/SaveManager.h"
#include "Save/NASaveGame.h"

ANAPlayerController::ANAPlayerController()
{
}

void ANAPlayerController::PawnPendingDestroy(APawn* InPawn)
{
	// 관전 중에 예전 Pawn이 뒤늦게 파괴되는 경우: Inactive로 바꾸지 않고 연결만 끊음
	if (IsInState(NAME_Spectating))
	{
		if (InPawn == GetPawn())
		{
			UnPossess();
		}
		return;
	}

	Super::PawnPendingDestroy(InPawn);
}

void ANAPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameOnly GameModeInput;
	SetInputMode(GameModeInput);

	SetInputMappingContext();

	if (IsLocalController())
	{
		if (ANAPlayerState* PS = GetPlayerState<ANAPlayerState>())
		{
			PS->RefreshAllNicknameVisibility();
		}
	}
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

	if (!IsLocalController())
		return;

	if (ANAPlayerState* PS = GetPlayerState<ANAPlayerState>())
	{
		PS->RefreshAllNicknameVisibility();
	}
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

void ANAPlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();

	if (!GetPawn())
	{
		ApplySpectateViewTarget();
	}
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

void ANAPlayerController::ChangeStateToSpectator()
{
	if (HasAuthority() == false)
	{
		return;
	}

	ChangeState(NAME_Spectating);
	ClientGotoState(NAME_Spectating);

	SwitchSpectateTarget(1);
}

void ANAPlayerController::ClientSetSpectateTarget_Implementation(APlayerState* Target)
{
	ClientSpectateTarget = Target;
	ApplySpectateViewTarget();
}

void ANAPlayerController::SetSpectateTarget(APlayerState* Target)
{
	SpectateTarget = Target;
	SetViewTarget(Target);
	ClientSetSpectateTarget(Target);
}

void ANAPlayerController::ApplySpectateViewTarget()
{
	if (!IsLocalController() || !IsInState(NAME_Spectating) || !ClientSpectateTarget)
	{
		return;
	}

	APawn* TargetPawn = ClientSpectateTarget->GetPawn();
	if (TargetPawn && GetViewTarget() != TargetPawn)
	{
		SetViewTarget(TargetPawn);
	}
}

void ANAPlayerController::SwitchSpectateTarget(int32 Dir)
{
	SetSpectateTarget(GetNextViewablePlayer(Dir));
}
