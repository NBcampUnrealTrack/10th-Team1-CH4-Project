// Copyright OneBee Studios. All rights reserved.

#include "Component/DisguiseComponent.h"

#include "Character/StudentCharacter.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/InteractionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/SkillType.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "Disguise/Interface/DisguisableInterface.h"
#include "Disguise/NADisguiseObject.h"
#include "Manager/DisguiseManager.h"
#include "Manager/GameSettingManager.h"
#include "Manager/PlayerEventManager.h"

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

	// 원래 외형(기본 메시·애님·캡슐)은 변신하면 바뀌어 나중에는 읽을 수 없으므로 BeginPlay에서 기억해 둔다.
	// 컨트롤러가 필요 없는 값이라 빙의 여부와 상관없이 설정된다.
	if (const AStudentCharacter* OwnerCharacter = GetOwner<AStudentCharacter>())
	{
		DefaultSkeletalMesh = OwnerCharacter->GetMesh()->GetSkeletalMeshAsset();
		DefaultAnimClass = OwnerCharacter->GetMesh()->GetAnimClass();
		DefaultCapsuleHeight = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		DefaultCapsuleRadius = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius();
	}

	if (GetWorld() && IsValid(GetWorld()->GetGameInstance()))
	{
		DisguiseManager = GetWorld()->GetGameInstance()->GetSubsystem<UDisguiseManager>();

		UGameSettingManager* GameSettingManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			DisguiseCooldown = GameSettingManager->GetStudentDisguiseCooldown();
		}
	}
}

void UDisguiseComponent::HandleDisguiseInput()
{
	ANAPlayerController* OwnerController = GetOwnerController();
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

	ANAPlayerCharacter* OwnerCharacter = Cast<ANAPlayerCharacter>(GetOwner());
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	EGamePhase GamePhase = GameState->GetGamePhase();

	if (NAPlayerState->IsDisguising())
	{
		if (GamePhase == EGamePhase::Lobby)
		{
			OwnerCharacter->SetReady(false);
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
	ANAPlayerController* OwnerController = GetOwnerController();
	if (!IsValid(OwnerController) || !IsValid(DisguiseManager) || !IsValid(GetOwnerMinigameComponent()))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = OwnerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	ANAPlayerCharacter* OwnerCharacter = Cast<ANAPlayerCharacter>(GetOwner());
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	OwnerCharacter->SetReady(true);
	NAPlayerState->SetReady(true);
	NAPlayerState->SetDisguising(true);
	DisguiseManager->Disguise(OwnerController, ReadyDisguiseDataAsset);
}

void UDisguiseComponent::TryToDisguiseInPlay()
{
	if (!bCanDisguise)
	{
		return;
	}

	UInteractionComponent* InteractionComponent = GetOwnerInteractionComponent();
	UStudentMinigameComponent* StudentMinigameComponent = GetOwnerMinigameComponent();
	if (!IsValid(InteractionComponent) || !IsValid(StudentMinigameComponent))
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
	ANAPlayerController* OwnerController = GetOwnerController();
	if (!IsValid(OwnerController) || !IsValid(DisguiseManager))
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

	// 스킬 슬롯 위젯에 쿨타임 시작 알림
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(OwnerController))
	{
		PlayerEventManager->NotifySkillCooldownStarted(ESkillType::Disguise, DisguiseCooldown);
	}

	NAPlayerState->SetDisguising(true);
	DisguiseManager->Disguise(OwnerController, TargetActor, MiniGameResult);
}

void UDisguiseComponent::Undisguise()
{
	ANAPlayerController* OwnerController = GetOwnerController();
	if (!IsValid(OwnerController) || !IsValid(DisguiseManager))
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

ANAPlayerController* UDisguiseComponent::GetOwnerController() const
{
	const APawn* OwnerPawn = GetOwner<APawn>();
	return IsValid(OwnerPawn) ? OwnerPawn->GetController<ANAPlayerController>() : nullptr;
}

UInteractionComponent* UDisguiseComponent::GetOwnerInteractionComponent() const
{
	const AStudentCharacter* OwnerCharacter = GetOwner<AStudentCharacter>();
	return IsValid(OwnerCharacter) ? OwnerCharacter->GetInteractionComponent() : nullptr;
}

UStudentMinigameComponent* UDisguiseComponent::GetOwnerMinigameComponent() const
{
	const AStudentCharacter* OwnerCharacter = GetOwner<AStudentCharacter>();
	return IsValid(OwnerCharacter) ? OwnerCharacter->GetStudentMinigameComponent() : nullptr;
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

	// 스킬 슬롯 위젯에 쿨타임 초기화 알림
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwner()))
	{
		PlayerEventManager->NotifySkillCooldownReset(ESkillType::Disguise);
	}
}
