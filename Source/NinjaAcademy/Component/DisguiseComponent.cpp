// Copyright OneBee Studios. All rights reserved.

#include "Component/DisguiseComponent.h"

#include "Character/StudentCharacter.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/InteractionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "Disguise/Interface/DisguisableInterface.h"
#include "Disguise/NADisguiseObject.h"
#include "Manager/DisguiseManager.h"
#include "Manager/GameSettingManager.h"

UDisguiseComponent::UDisguiseComponent()
	: TargetActor(nullptr)
	, bCanDisguise(true)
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

	if (GetWorld() && IsValid(GetWorld()->GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			DisguiseCooldown = GameSettingManager->GetStudentDisguiseCooldown();
		}
	}
}

void UDisguiseComponent::HandleDisguiseInput()
{
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	if (!IsValid(OwnerController))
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
		else if (GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play)
		{
			TryToDisguiseInPlay();
		}
	}
}

void UDisguiseComponent::TryToDisguiseInLobby()
{
	if (!IsValid(DisguiseManager) || !IsValid(StudentMinigameComponent))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = OwnerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	NAPlayerState->SetReady(true);
	NAPlayerState->SetDisguising(true);
	DisguiseManager->Disguise(OwnerController, ReadyDisguiseDataAsset);
}

void UDisguiseComponent::TryToDisguiseInPlay()
{
	if (!bCanDisguise || !IsValid(StudentMinigameComponent) || StudentMinigameComponent->IsInMiniGame())
	{
		return;
	}

	// 상호작용 가능한 오브젝트를 포커스 하고 있을 때만 둔갑 시도(미니게임 시작)
	TargetActor = InteractionComponent->GetInteractiveActor();
	if (!IsValid(TargetActor))
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return;
	}

	ANAAnimalBase* Animal = Cast<ANAAnimalBase>(TargetActor);
	if (Animal != nullptr && Animal->CanDisguise_Implementation(Owner) == false)
	{
		return;
	}

	ANADisguiseObject* Object = Cast<ANADisguiseObject>(TargetActor);
	if (Object != nullptr && Object->CanDisguise_Implementation(Owner) == false)
	{
		return;
	}

	// 변신 대상의 난이도(커맨드 개수)를 데이터 에셋에서 가져와 미니게임을 시작한다.
	// 데이터 에셋이 지정되지 않은 대상이면 TryDisguise의 기본 개수를 사용한다.
	const UDisguiseDataAsset* DisguiseDataAsset = IDisguisableInterface::Execute_GetDisguiseDataAsset(TargetActor);
	if (IsValid(DisguiseDataAsset))
	{
		StudentMinigameComponent->TryDisguise(DisguiseDataAsset->MiniGameCommandCount);
	}
	else
	{
		StudentMinigameComponent->TryDisguise();
	}
}

void UDisguiseComponent::Disguise(EMiniGameResult MiniGameResult)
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

	bCanDisguise = false;

	GetWorld()->GetTimerManager().SetTimer(DisguiseTimer, this, &UDisguiseComponent::ResetDisguiseCooldown, DisguiseCooldown, false);

	NAPlayerState->SetDisguising(true);
	DisguiseManager->Disguise(OwnerController, TargetActor, MiniGameResult);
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

void UDisguiseComponent::SetOwner(AStudentCharacter* Owner)
{
	if (!IsValid(Owner))
	{
		return;
	}

	OwnerCharacter = Owner;

	SetSetting();
}

void UDisguiseComponent::SetSetting()
{
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	if (!IsValid(OwnerCharacter->GetController()))
	{
		return;
	}

	OwnerController = Cast<ANAPlayerController>(OwnerCharacter->GetController());

	InteractionComponent = OwnerCharacter->GetInteractionComponent();
	StudentMinigameComponent = OwnerCharacter->GetStudentMinigameComponent();

	if (IsValid(GetWorld()) && IsValid(GetWorld()->GetGameInstance()))
	{
		DisguiseManager = GetWorld()->GetGameInstance()->GetSubsystem<UDisguiseManager>();
	}

	DefaultSkeletalMesh = OwnerCharacter->GetMesh()->GetSkeletalMeshAsset();
	DefaultAnimClass = OwnerCharacter->GetMesh()->GetAnimClass();
	DefaultCapsuleHeight = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	DefaultCapsuleRadius = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius();
}

void UDisguiseComponent::SetPlayerForm(EPlayerFormType NewForm)
{
	if (PlayerForm != NewForm)
	{
		PlayerForm = NewForm;
		OnPlayerFormChanged.Broadcast(PlayerForm);
	}
}

void UDisguiseComponent::ResetDisguiseCooldown()
{
	GetWorld()->GetTimerManager().ClearTimer(DisguiseTimer);

	bCanDisguise = true;
}
