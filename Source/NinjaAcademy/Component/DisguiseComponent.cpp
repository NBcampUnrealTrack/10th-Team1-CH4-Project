// Copyright OneBee Studios. All rights reserved.

#include "Component/DisguiseComponent.h"

#include "Character/StudentCharacter.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/InteractionComponent.h"
#include "Component/SkillCooldownComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/SkillType.h"
#include "Disguise/Interface/DisguisableInterface.h"
#include "Disguise/NADisguiseObject.h"
#include "Manager/DisguiseManager.h"
#include "Net/UnrealNetwork.h"
#include "UI/NAUIManagerSubsystem.h"

UDisguiseComponent::UDisguiseComponent()
	: TargetActor(nullptr)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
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

	EGamePhase GamePhase = GameState->GetGamePhase();

	if (NAPlayerState->IsDisguising())
	{
		// 변신 해제는 서버가 처리한다. (리슨 서버 호스트는 바로 실행됨)
		ServerRequestUndisguise();
	}
	else if (GamePhase == EGamePhase::Lobby || GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play)
	{
		TryToDisguise();
	}
}

void UDisguiseComponent::TryToDisguise()
{
	// 쿨타임 중이면 서버에 요청하지 않는다. 로비에서는 변신 쿨타임이 없다. (최종 판정은 서버가 한다)
	if (IsInLobby() == false)
	{
		const AStudentCharacter* OwnerCharacter = GetOwner<AStudentCharacter>();
		const USkillCooldownComponent* SkillCooldownComponent = IsValid(OwnerCharacter) ? OwnerCharacter->GetSkillCooldownComponent() : nullptr;
		if (!IsValid(SkillCooldownComponent) || SkillCooldownComponent->IsOnCooldown(ESkillType::Disguise))
		{
			return;
		}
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

	// 서버에 미니게임을 요청한다. 커맨드 개수(대상 난이도)와 제한시간은 서버가 정한다.
	StudentMinigameComponent->TryDisguise(TargetActor);
}

bool UDisguiseComponent::ApplyDisguise(AActor* DisguiseTargetActor, EMiniGameResult MiniGameResult)
{
	AStudentCharacter* Student = GetOwner<AStudentCharacter>();
	if (!IsValid(Student) || Student->HasAuthority() == false || !IsValid(DisguiseManager))
	{
		return false;
	}

	ANAPlayerState* NAPlayerState = Student->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return false;
	}

	// 외형, 위치, 점수 적용
	// 변신 쿨타임은 변신에 성공하면 서버가 미니게임 판정 때 시작한다. (UStudentMinigameComponent::FinishServerSession)
	if (DisguiseManager->Disguise(Student, DisguiseTargetActor, MiniGameResult) == false)
	{
		return false;
	}

	Student->ClearDisguiseFailurePart();
	NAPlayerState->SetDisguising(true);
	Student->MulticastPlayDisguiseEffect();

	return true;
}

void UDisguiseComponent::Undisguise()
{
	AStudentCharacter* Student = GetOwner<AStudentCharacter>();
	if (!IsValid(Student) || Student->HasAuthority() == false || !IsValid(DisguiseManager))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = Student->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	NAPlayerState->SetDisguising(false);
	DisguiseManager->Undisguise(Student);
}

void UDisguiseComponent::ServerRequestUndisguise_Implementation()
{
	// 변신 중일 때만 해제한다. (해제 요청이 여러 번 도착한 경우 등)
	const AStudentCharacter* Student = GetOwner<AStudentCharacter>();
	const ANAPlayerState* NAPlayerState = IsValid(Student) ? Student->GetPlayerState<ANAPlayerState>() : nullptr;
	if (!IsValid(NAPlayerState) || NAPlayerState->IsDisguising() == false)
	{
		return;
	}

	Undisguise();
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
	// 변신 형태는 서버가 정한다.
	const AActor* Owner = GetOwner();
	if (!IsValid(Owner) || Owner->HasAuthority() == false || PlayerForm == NewForm)
	{
		return;
	}

	const EPlayerFormType OldForm = PlayerForm;
	PlayerForm = NewForm;

	// 서버는 OnRep이 불리지 않으므로 직접 처리한다. (리슨 서버 호스트의 HUD, 입력 매핑)
	HandlePlayerFormChanged(OldForm);
}

void UDisguiseComponent::OnRep_PlayerForm(EPlayerFormType OldForm)
{
	HandlePlayerFormChanged(OldForm);
}

void UDisguiseComponent::HandlePlayerFormChanged(EPlayerFormType OldForm)
{
	OnPlayerFormChanged.Broadcast(PlayerForm);

	// 동물 입력 매핑(울음소리 등)은 조종하는 로컬 플레이어에게만 추가/제거한다.
	ANAPlayerController* OwnerController = GetOwnerController();
	if (!IsValid(OwnerController) || OwnerController->IsLocalController() == false)
	{
		return;
	}

	if (PlayerForm == EPlayerFormType::Animal)
	{
		OwnerController->AddAnimalMappingContext();
	}
	else if (OldForm == EPlayerFormType::Animal)
	{
		OwnerController->RemoveAnimalMappingContext();
	}
}

void UDisguiseComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, PlayerForm);
}
