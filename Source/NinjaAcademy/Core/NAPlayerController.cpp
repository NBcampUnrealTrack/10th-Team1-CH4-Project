// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerController.h"

#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

#include "Character/NAPlayerCharacter.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Component/CameraOcclusionComponent.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/SpectatorPawn.h"
#include "Manager/SaveManager.h"
#include "Save/NASaveGame.h"
#include "UI/NASpectatorPanelWidget.h"
#include "UI/NAUIManagerSubsystem.h"

ANAPlayerController::ANAPlayerController()
{
	CameraOcclusionComponent = CreateDefaultSubobject<UCameraOcclusionComponent>(TEXT("Camera Occlusion Component"));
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
		CameraOcclusionComponent->SetComponentTickEnabled(true); // 내 화면에서만 벽 페이드를 처리한다.

		// 호스트: PS가 이미 존재하므로 여기서 전체 재계산 (클라이언트는 OnRep_PlayerState에서 처리)
		if (const ANAPlayerState* NAPlayerState = GetPlayerState<ANAPlayerState>())
		{
			NAPlayerState->RefreshAllCharacterVisibility();
			NAPlayerState->RefreshAllNicknameVisibility();
		}
	}
}

void ANAPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	if (!IsLocalController())
	{
		return;
	}

	// 클라이언트: "보는 사람"인 로컬 PS가 확정되는 시점이므로 전체 재계산
	const ANAPlayerState* NAPlayerState = GetPlayerState<ANAPlayerState>();
	if (IsValid(NAPlayerState))
	{
		NAPlayerState->RefreshAllNicknameVisibility();
	}

	if (IsValid(GetPawn()))
	{
		ANAPlayerCharacter* MyPawn = Cast<ANAPlayerCharacter>(GetPawn());
		if (IsValid(MyPawn))
		{
			// MyPawn->SetCharacterVisibility();
			NAPlayerState->RefreshAllCharacterVisibility();
		}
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

	if (!GetPawn()) // 관전 상태인 경우
	{
		ApplySpectateViewTarget();
	}
}

void ANAPlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);

	// TODO: 레벨 이동 후 이동 불가 현상 확인이 끝나면 제거할 임시 로그
	UE_LOG(LogTemp, Warning,
		   TEXT("[IMC] AcknowledgePossession %s Local=%d NetMode=%d P=%s GetPawn=%s"),
		   *GetName(),
		   IsLocalController(),
		   static_cast<int32>(GetNetMode()),
		   *GetNameSafe(P),
		   *GetNameSafe(GetPawn()));

	// 레벨 이동 직후에는 BeginPlay 시점에 Pawn이 아직 없을 수 있다(관전 IMC만 붙거나 Move/Look IMC가 빠질 수 있음).
	// 그래서 Pawn을 받을 때마다 IMC를 다시 적용한다. tear-off 경로에서는 P가 null로 들어올 수 있다.
	if (IsValid(P))
	{
		SetInputMappingContext();
	}
}

void ANAPlayerController::SetInputMappingContext()
{
	if (!IsLocalController())
	{
		return;
	}

	// TODO: 레벨 이동 후 이동 불가 현상 확인이 끝나면 제거할 임시 로그
	UE_LOG(LogTemp, Warning,
		   TEXT("[IMC] SetInputMappingContext %s NetMode=%d Pawn=%s SpectatorPawn=%s State=%s"),
		   *GetName(),
		   static_cast<int32>(GetNetMode()),
		   *GetNameSafe(GetPawn()),
		   *GetNameSafe(GetSpectatorPawn()),
		   *GetStateName().ToString());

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

	Subsystem->ClearAllMappings();
	Subsystem->AddMappingContext(AdditionalMappingContext, 0);

	NAPlayerCharacter = Cast<ANAPlayerCharacter>(GetPawn());

	if (Cast<AStudentCharacter>(NAPlayerCharacter)) // 학생인 경우 학생 관련 IMC 추가
	{
		// 공통 move, look IMC
		Subsystem->AddMappingContext(MoveMappingContext, 0);
		Subsystem->AddMappingContext(LookMappingContext, 0);

		// 학생 IMC
		Subsystem->AddMappingContext(StudentInteractionMappingContext, 0);
		// 미니게임 IMC는 미니게임 시작 시 추가되므로 여기서는 추가하지 않음
	}
	else if (Cast<AProfessorCharacter>(NAPlayerCharacter)) // 교수인 경우 교수 관련 IMC 추가
	{
		// 공통 move, look IMC
		Subsystem->AddMappingContext(MoveMappingContext, 0);
		Subsystem->AddMappingContext(LookMappingContext, 0);

		// 교수 IMC
		Subsystem->AddMappingContext(ProfessorMappingContext, 0);
	}
	else if (GetSpectatorPawn())
	{
		// 관전자 IMC
		Subsystem->AddMappingContext(SpectatorMappingContext, 0);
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

void ANAPlayerController::ResetGameplayInput()
{
	if (!IsLocalController())
	{
		return;
	}

	// 눌림 상태 초기화. Enhanced Input이 진행 중인 액션에 Canceled를 발생시킴
	FlushPressedKeys();

	// bSendTriggeredEventsWhenInputIsFlushed 옵션이 꺼져 있어 이벤트가 오지 않았을 때의 방지 코드
	NAPlayerCharacter = GetPawn<ANAPlayerCharacter>();
	if (IsValid(NAPlayerCharacter))
	{
		NAPlayerCharacter->ForceStopRunning();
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

void ANAPlayerController::ClientSetSpectateTarget_Implementation(APlayerState* Target, bool bCanSwitchTarget)
{
	ClientSpectateTarget = Target;
	ApplySpectateViewTarget();

	UNAUIManagerSubsystem* UIManager = GetLocalPlayer()->GetSubsystem<UNAUIManagerSubsystem>();
	if (IsValid(UIManager))
	{
		UUserWidget* Panel = UIManager->ShowSpectatorPanel();

		if (UNASpectatorPanelWidget* SpectatorPanel = Cast<UNASpectatorPanelWidget>(Panel))
		{
			if (SpectatorPanel->OnNextRequested.IsBoundToObject(this) == false)
			{
				SpectatorPanel->OnNextRequested.AddUObject(this, &ANAPlayerController::ServerSwitchSpectateTarget, 1);
				SpectatorPanel->OnPreviousRequested.AddUObject(this, &ANAPlayerController::ServerSwitchSpectateTarget, -1);
			}
			if (ANAPlayerState* NAPS = Cast<ANAPlayerState>(Target))
			{
				SpectatorPanel->SetSpectatorTarget(FText::FromString(NAPS->GetNickname()), NAPS->GetRoleType(), bCanSwitchTarget);
			}
			else
			{
				SpectatorPanel->ClearSpectatorTarget();
			}
		}
	}
}

void ANAPlayerController::SetSpectateTarget(APlayerState* Target)
{
	SpectateTarget = Target;
	SetViewTarget(Target);

	APlayerState* Next = GetNextViewablePlayer(1); // 마땅한 다른 대상이 없으면 원래 ViewTarget 반환
	ClientSetSpectateTarget(Target, Target != Next);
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

	SetInputMappingContext();
}

void ANAPlayerController::JudgeCanSwitchViewTarget()
{
	APlayerState* Next = GetNextViewablePlayer(1); // 마땅한 다른 대상이 없으면 원래 ViewTarget 반환
	ClientSetEnabledSwitchViewTargetButton(SpectateTarget != Next);
}

void ANAPlayerController::ServerSwitchSpectateTarget_Implementation(const int32 Dir)
{
	if (IsInState(NAME_Spectating) == false)
	{
		return;
	}

	SwitchSpectateTarget(Dir >= 0 ? 1 : -1); // 클라이언트가 보낸 값은 1 or -1로 제한.
}

void ANAPlayerController::ClientSetEnabledSwitchViewTargetButton_Implementation(const bool bCanSwitchTarget)
{
	UNAUIManagerSubsystem* UIManager = GetLocalPlayer()->GetSubsystem<UNAUIManagerSubsystem>();
	if (IsValid(UIManager))
	{
		if (UNASpectatorPanelWidget* Panel = Cast<UNASpectatorPanelWidget>(UIManager->ShowSpectatorPanel()))
		{
			Panel->SetEnableSwitchButton(bCanSwitchTarget);
		}
	}
}

void ANAPlayerController::SwitchSpectateTarget(const int32 Dir)
{
	SetSpectateTarget(GetNextViewablePlayer(Dir));
}

void ANAPlayerController::GetPlayerViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	// 서버가 원격 관전자에게 보낼 액터를 고를 때(NetCullDistance 관련성 판정) 쓰는 기준 위치.
	// 기본 구현은 클라이언트가 보낸 SpectatorPawn 위치(탈락 지점에 고정)를 쓰기 때문에,
	// 관전 대상이 멀어지면 스폰된 오브젝트/동물이 컬링되어 사라진다. 그래서 관전 대상 폰의 위치를 기준으로 한다.
	if (HasAuthority() && !IsLocalController() && IsInState(NAME_Spectating))
	{
		const APawn* TargetPawn = IsValid(SpectateTarget) ? SpectateTarget->GetPawn() : nullptr;
		if (IsValid(TargetPawn))
		{
			OutLocation = TargetPawn->GetActorLocation();
			OutRotation = TargetPawn->GetViewRotation();
			return;
		}
	}

	Super::GetPlayerViewPoint(OutLocation, OutRotation);
}
