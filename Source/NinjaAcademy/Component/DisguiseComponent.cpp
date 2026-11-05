// Copyright OneBee Studios. All rights reserved.

#include "Component/DisguiseComponent.h"

#include "Character/StudentCharacter.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/InteractionComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Manager/DisguiseManager.h"

UDisguiseComponent::UDisguiseComponent()
	: DisguiseCooldown(10.f)
	, TargetActor(nullptr)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	if (IsValid(GetWorld()))
	{
		GetWorld()->GetTimerManager().ClearTimer(DisguiseTimer);
	}
}

void UDisguiseComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = CastChecked<AStudentCharacter>(GetOwner());
	OwnerController = OwnerCharacter ? CastChecked<ANAPlayerController>(OwnerCharacter->GetController()) : nullptr;

	InteractionComponent = OwnerCharacter ? OwnerCharacter->GetInteractionComponent() : nullptr;
	StudentMinigameComponent = OwnerCharacter ? OwnerCharacter->GetStudentMinigameComponent() : nullptr;

	if (IsValid(GetWorld()) && IsValid(GetWorld()->GetGameInstance()))
	{
		DisguiseManager = GetWorld()->GetGameInstance()->GetSubsystem<UDisguiseManager>();
	}

	DefaultSkeletalMesh = OwnerCharacter ? OwnerCharacter->GetMesh()->GetSkeletalMeshAsset() : nullptr;
	DefaultAnimClass = OwnerCharacter ? OwnerCharacter->GetMesh()->GetAnimClass() : nullptr;
}

void UDisguiseComponent::HandleDisguiseInput()
{
	if (!IsValid(OwnerCharacter) || !IsValid(OwnerController))
	{
		return;
	}

	ANAGameState* GameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(GameState))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = OwnerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	EGamePhase GamePhase = GameState->GetGamePhase();

	if (NAPlayerState->IsDisguising())
	{
		if (GamePhase == EGamePhase::Lobby)
		{
			NAPlayerState->SetReady(false);
		}

		Undisguise();
	}
	else
	{
		if (GamePhase == EGamePhase::Lobby)
		{
			TryToDisguiseInLobby();
		}
		else if (GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::InProgress)
		{
			TryToDisguiseInPlay();
		}
	}
}

void UDisguiseComponent::TryToDisguiseInLobby()
{
	/* TODO : update logic for when the player is in the lobby. */
	if (!IsValid(DisguiseManager) || !IsValid(StudentMinigameComponent))
	{
		return;
	}

	// StudentMinigameComponent->TryDisguise();

	// if succeed
	ANAPlayerState* NAPlayerState = OwnerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	NAPlayerState->SetReady(true);
	NAPlayerState->SetDisguising(true);
	DisguiseManager->Disguise(OwnerController, ReadyDisguiseSkeletalMesh, ReadyDisguiseAnimClass);
}

void UDisguiseComponent::TryToDisguiseInPlay()
{
	// 상호작용 가능한 오브젝트를 포커스 하고 있을 때만 둔갑 시도(미니게임 시작)
	TargetActor = InteractionComponent->GetInteractiveActor();
	if (!IsValid(TargetActor))
	{
		return;
	}

	StudentMinigameComponent->TryDisguise();
}

void UDisguiseComponent::Disguise()
{
	if (!IsValid(DisguiseManager) || !bCanDisguise)
	{
		return;
	}

	ANAPlayerState* NAPlayerState = OwnerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	bCanDisguise = false;

	GetWorld()->GetTimerManager().SetTimer(DisguiseTimer, this, &UDisguiseComponent::ResetDisguiseCooldown, DisguiseCooldown, false);

	NAPlayerState->SetDisguising(true);
	DisguiseManager->Disguise(OwnerController, TargetActor);
}

void UDisguiseComponent::Undisguise()
{
	if (!IsValid(DisguiseManager))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = OwnerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	NAPlayerState->SetDisguising(false);
	DisguiseManager->Undisguise(OwnerController);
}

void UDisguiseComponent::ResetDisguiseCooldown()
{
	GetWorld()->GetTimerManager().ClearTimer(DisguiseTimer);

	bCanDisguise = true;
}
