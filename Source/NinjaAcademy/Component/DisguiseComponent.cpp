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
#include "UI/NAUIManagerSubsystem.h"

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
	else if (GamePhase == EGamePhase::Lobby || GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play)
	{
		TryToDisguise();
	}
}

void UDisguiseComponent::TryToDisguise()
{
	// 로비에서는 변신 쿨타임이 없다.
	if (!bCanDisguise && !IsInLobby())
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

	// 근처에 변신할 자리가 없으면(너무 좁은 곳) 미니게임을 시작하지 않음 (자리는 변신 성공 때 다시 찾음)
	FVector DisguiseLocation;
	FRotator DisguiseRotation;
	if (TargetActor->Implements<UDisguisableInterface>() && IDisguisableInterface::Execute_CanDisguise(TargetActor, Owner, DisguiseLocation, DisguiseRotation) == false)
	{
		APlayerController* PlayerController = Cast<APlayerController>(GetOwnerController());
		if (PlayerController == nullptr)
		{
			return;
		}

		ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();

		if (LocalPlayer == nullptr)
		{
			return;
		}

		UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();

		if (UIManager)
		{
			UIManager->ShowDisguiseFail();
		}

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

	const bool bInLobby = IsInLobby();

	// 로비에서는 변신 쿨타임이 없다.
	if (!bInLobby)
	{
		bCanDisguise = false;

		GetWorld()->GetTimerManager().SetTimer(DisguiseTimer, this, &UDisguiseComponent::ResetDisguiseCooldown, DisguiseCooldown, false);

		// 스킬 슬롯 위젯에 쿨타임 시작 알림
		if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(OwnerController))
		{
			PlayerEventManager->NotifySkillCooldownStarted(ESkillType::Disguise, DisguiseCooldown);
		}
	}

	NAPlayerState->SetDisguising(true);
	DisguiseManager->Disguise(OwnerController, TargetActor, MiniGameResult);

	// 로비에서는 변신하면 준비 상태가 된다. (변신을 풀면 HandleDisguiseInput에서 준비가 해제된다)
	if (bInLobby)
	{
		if (ANAPlayerCharacter* OwnerCharacter = GetOwner<ANAPlayerCharacter>())
		{
			OwnerCharacter->SetReady(true);
		}
		NAPlayerState->SetReady(true);
	}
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

bool UDisguiseComponent::IsInLobby() const
{
	const UWorld* World = GetWorld();
	const ANAGameState* GameState = IsValid(World) ? World->GetGameState<ANAGameState>() : nullptr;
	return IsValid(GameState) && GameState->GetGamePhase() == EGamePhase::Lobby;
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
