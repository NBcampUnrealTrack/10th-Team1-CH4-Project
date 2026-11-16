// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "NinjaAcademy.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalEatingComponent.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/DisguiseComponent.h"
#include "Component/InteractionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NACollision.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/PlayerFormType.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "UI/NAUIManagerSubsystem.h"

namespace
{
// 위치 고정 중 회전 방향을 서버에 보내는 최소 간격(초). 약 30Hz.
constexpr double LockedYawSyncInterval = 1.0 / 30.0;
} // namespace

AStudentCharacter::AStudentCharacter()
{
	DisguiseStaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disguise Static Mesh"));
	DisguiseStaticMeshComponent->SetupAttachment(GetRootComponent());
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_Student);

	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));
	DisguiseComponent = CreateDefaultSubobject<UDisguiseComponent>(TEXT("Disguise Component"));
	StudentMinigameComponent = CreateDefaultSubobject<UStudentMinigameComponent>(TEXT("Student Minigame Component"));
	AnimalCryingComponent = CreateDefaultSubobject<UAnimalCryingComponent>(TEXT("Animal Crying Component"));
	AnimalEatingComponent = CreateDefaultSubobject<UAnimalEatingComponent>(TEXT("Animal Eating Component"));

	if (IsValid(GetMesh()))
	{
		GetMesh()->SetCollisionObjectType(ECC_Student);
	}
}

void AStudentCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 이동 고정을 해제할 때 되돌릴 기본값
	bDefaultOrientRotationToMovement = GetCharacterMovement()->bOrientRotationToMovement;

	DisguiseStaticMeshComponent->SetStaticMesh(nullptr);

	SetActorComponentSetting();
}

void AStudentCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(DisguiseAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleDisguiseInput);

		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleViewInfoInput);
		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Completed, this, &AStudentCharacter::HandleStopViewingInfoInput);
		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Canceled, this, &AStudentCharacter::HandleStopViewingInfoInput);

		EnhancedInput->BindAction(CryAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleCryInput);
		EnhancedInput->BindAction(EatAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleEatInput);

		EnhancedInput->BindAction(MiniGameUpAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameUpInput);
		EnhancedInput->BindAction(MiniGameDownAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameDownInput);
		EnhancedInput->BindAction(MiniGameLeftAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameLeftInput);
		EnhancedInput->BindAction(MiniGameRightAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameRightInput);

		EnhancedInput->BindAction(RotationLockAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleRotationLockStarted);
		EnhancedInput->BindAction(RotationLockAction, ETriggerEvent::Completed, this, &AStudentCharacter::HandleRotationLockEnded);
		EnhancedInput->BindAction(RotationLockAction, ETriggerEvent::Canceled, this, &AStudentCharacter::HandleRotationLockEnded);

		EnhancedInput->BindAction(PositionLockAction, ETriggerEvent::Started, this, &AStudentCharacter::HandlePositionLockStarted);
		EnhancedInput->BindAction(PositionLockAction, ETriggerEvent::Completed, this, &AStudentCharacter::HandlePositionLockEnded);
		EnhancedInput->BindAction(PositionLockAction, ETriggerEvent::Canceled, this, &AStudentCharacter::HandlePositionLockEnded);
	}
}

void AStudentCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, DisguiseStaticMesh);
	DOREPLIFETIME(ThisClass, DisguiseStaticMeshLocation);
}

void AStudentCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (IsLocallyControlled())
	{
		InteractionComponent->SetComponentTickEnabled(true);

		// 재빙의 시 입력 매핑이 다시 구성되므로, 버튼을 뗐다는 이벤트를 놓쳤을 수 있다.
		ClearMovementLock();
	}
}

void AStudentCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 이동 고정 입력은 이 캐릭터를 조종하는 로컬 플레이어의 것만 처리한다.
	if (!IsLocallyControlled())
	{
		return;
	}

	const EMovementLockMode DesiredMode = ResolveMovementLockMode();
	if (DesiredMode != MovementLockMode)
	{
		SetMovementLockMode(DesiredMode);
	}
}

bool AStudentCharacter::CanBeBaseForCharacter(APawn* Pawn) const
{
	if (!IsValid(GetPlayerState()))
	{
		return false;
	}

	ANAPlayerState* NAPlayerState = Cast<ANAPlayerState>(GetPlayerState());
	if (!IsValid(NAPlayerState))
	{
		return false;
	}

	if (NAPlayerState->IsDisguising())
	{
		return true;
	}

	return Super::CanBeBaseForCharacter(Pawn);
}

UPrimitiveComponent* AStudentCharacter::GetDisguiseBodyComponent() const
{
	// 물체 변신 = 리플리케이트된 DisguiseStaticMesh가 있음
	if (DisguiseStaticMesh != nullptr)
	{
		return DisguiseStaticMeshComponent;
	}

	// 동물 변신 / 학생 모습은 부모에서 판단
	return Super::GetDisguiseBodyComponent();
}

void AStudentCharacter::Disguise(EMiniGameResult MiniGameResult)
{
	if (!IsLocallyControlled() || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->Disguise(MiniGameResult);
}

void AStudentCharacter::SetPlayerObjectDisguiseData(FObjectDisguiseData ObjectDisguiseData)
{
	ServerSetPlayerObjectDisguiseData(ObjectDisguiseData);
}

void AStudentCharacter::SetPlayerAnimalComponent(UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound)
{
	ServerSetPlayerAnimalComponent(CryMontage, EatMontage, CrySound);
}

void AStudentCharacter::OnHitByShuriken()
{
	UKismetSystemLibrary::PrintString(this, FString(TEXT("HitByShuriken")));

	if (ANAPlayerState* NAPS = GetPlayerState<ANAPlayerState>())
	{
		NAPS->SetAlive(false);
	}
	if (ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController()))
	{
		NAPC->ChangeStateToSpectator();
	}
	SetLifeSpan(2.f); // 사망 이펙트 등을 출력할 시간

	MulticastDisableStudent();
	// ClientGetFaint(); // 테스트용 5초 기절
}

void AStudentCharacter::MulticastDisableStudent_Implementation()
{
	// 미니게임 도중 탈락한 경우, 로컬 플레이어의 미니게임 UI와 타이머를 정리한다.
	// 그 외 머신(다른 플레이어)에서는 bInMiniGame이 false라 바로 반환한다.
	if (IsValid(StudentMinigameComponent))
	{
		StudentMinigameComponent->CancelMiniGame();
	}

	DisablePawn();
}

void AStudentCharacter::ClientGetFaint_Implementation()
{
	ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController());
	if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(NAPC->GetLocalPlayer()))
	{
		Sub->RemoveMappingContext(NAPC->MoveMappingContext);
		UKismetSystemLibrary::PrintString(this, FString(TEXT("Removed MoveInput")));
	}
	ForceStopRunning();

	FTimerHandle FaintTimer;
	GetWorldTimerManager().SetTimer(FaintTimer, this, &AStudentCharacter::RecoverFromFaint, 5.f, false);
}

void AStudentCharacter::RecoverFromFaint()
{
	ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController());
	if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(NAPC->GetLocalPlayer()))
	{
		Sub->AddMappingContext(NAPC->MoveMappingContext, 0);
	}
}

void AStudentCharacter::ActivateXRay()
{
	DisguiseStaticMeshComponent->SetRenderCustomDepth(true);
	DisguiseStaticMeshComponent->SetCustomDepthStencilValue(CUSTOM_STENCIL_XRAY);
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(CUSTOM_STENCIL_XRAY);
}

void AStudentCharacter::DeactivateXRay()
{
	DisguiseStaticMeshComponent->SetRenderCustomDepth(false);
	GetMesh()->SetRenderCustomDepth(false);
}

void AStudentCharacter::OnRep_SetDisguiseStaticMesh()
{
	if (!IsValid(DisguiseStaticMeshComponent))
	{
		return;
	}

	DisguiseStaticMeshComponent->SetStaticMesh(DisguiseStaticMesh);
	DisguiseStaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_Student);
	DisguiseStaticMeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
	DisguiseStaticMeshComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	DisguiseStaticMeshComponent->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_Yes;

	DisguiseStaticMeshComponent->SetRelativeLocation(DisguiseStaticMeshLocation);
}

void AStudentCharacter::ServerSetPlayerObjectDisguiseData_Implementation(FObjectDisguiseData ObjectDisguiseData)
{
	DisguiseStaticMesh = ObjectDisguiseData.StaticMesh;
	DisguiseStaticMeshLocation = ObjectDisguiseData.StaticMeshLocation;

	OnRep_SetDisguiseStaticMesh();
}

void AStudentCharacter::ServerSetPlayerAnimalComponent_Implementation(UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound)
{
	AnimalCryingComponent->SetMontage(CryMontage);
	AnimalCryingComponent->SetSound(CrySound);
	AnimalEatingComponent->SetMontage(EatMontage);
}

void AStudentCharacter::HandleDisguiseInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->HandleDisguiseInput();
}

void AStudentCharacter::HandleExitInput(const FInputActionValue& InValue)
{
	// 미니게임 중에는 Esc가 메뉴 대신 미니게임을 취소한다.
	if (IsValid(StudentMinigameComponent) && StudentMinigameComponent->IsInMiniGame())
	{
		// 폰이 계속 유지되므로 이동·시점 입력도 메인게임 상태로 되돌린다.
		StudentMinigameComponent->CancelMiniGame(true);
		return;
	}

	// Esc 메뉴가 열리면 입력이 UI로 넘어가 버튼을 뗐다는 이벤트를 받지 못할 수 있으므로 이동 고정을 풀어 둔다.
	ClearMovementLock();

	Super::HandleExitInput(InValue);
}

void AStudentCharacter::HandleMoveInput(const FInputActionValue& InValue)
{
	if (MovementLockMode != EMovementLockMode::PositionLock)
	{
		Super::HandleMoveInput(InValue);
		return;
	}

	// 위치 고정: 이동하지 않고, 좌우 입력(A/D)으로 제자리에서 회전한다. 앞뒤 입력(W/S)은 무시한다.
	const FVector2D MoveInput = InValue.Get<FVector2D>();
	if (FMath::IsNearlyZero(MoveInput.Y) || !IsValid(GetWorld()))
	{
		return;
	}

	const float DeltaYaw = MoveInput.Y * PositionLockTurnRate * GetWorld()->GetDeltaSeconds();

	// CharacterMovement를 통해 돌려야 변신 메시(머리, 꼬리, 긴 물체)가 벽에 박히는 회전이 막힌다.
	GetCharacterMovement()->MoveUpdatedComponent(FVector::ZeroVector, GetActorRotation() + FRotator(0.f, DeltaYaw, 0.f), false);

	// 서버가 아니면 돌린 방향을 서버에 알린다. 서버가 이를 다른 플레이어에게 복제한다.
	if (!HasAuthority())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now - LastLockedYawSyncTime >= LockedYawSyncInterval)
		{
			LastLockedYawSyncTime = Now;
			ServerSetLockedYaw(GetActorRotation().Yaw);
		}
	}
}

bool AStudentCharacter::CanJumpInternal_Implementation() const
{
	if (MovementLockMode == EMovementLockMode::PositionLock)
	{
		return false;
	}

	return Super::CanJumpInternal_Implementation();
}

void AStudentCharacter::ClearMovementLock()
{
	bRotationLockHeld = false;
	bPositionLockHeld = false;

	if (IsLocallyControlled() && MovementLockMode != EMovementLockMode::None)
	{
		SetMovementLockMode(EMovementLockMode::None);
	}
}

void AStudentCharacter::HandleRotationLockStarted(const FInputActionValue& InValue)
{
	bRotationLockHeld = true;
}

void AStudentCharacter::HandleRotationLockEnded(const FInputActionValue& InValue)
{
	bRotationLockHeld = false;
}

void AStudentCharacter::HandlePositionLockStarted(const FInputActionValue& InValue)
{
	bPositionLockHeld = true;
}

void AStudentCharacter::HandlePositionLockEnded(const FInputActionValue& InValue)
{
	bPositionLockHeld = false;
}

EMovementLockMode AStudentCharacter::ResolveMovementLockMode() const
{
	// 현재 모드의 버튼이 계속 눌려 있으면 유지한다. (먼저 누른 쪽 우선)
	if (MovementLockMode == EMovementLockMode::RotationLock && bRotationLockHeld)
	{
		return EMovementLockMode::RotationLock;
	}
	if (MovementLockMode == EMovementLockMode::PositionLock && bPositionLockHeld)
	{
		return EMovementLockMode::PositionLock;
	}

	// 켜진 모드가 없거나 그 버튼을 뗐다면, 아직 눌려 있는 버튼 중에서 고른다.
	// 같은 프레임에 동시에 눌렀다면 회전 고정이 우선이다.
	if (bRotationLockHeld)
	{
		return EMovementLockMode::RotationLock;
	}
	if (bPositionLockHeld)
	{
		return EMovementLockMode::PositionLock;
	}

	return EMovementLockMode::None;
}

void AStudentCharacter::SetMovementLockMode(EMovementLockMode NewMode)
{
	// 서버도 같은 모드여야 이동 처리와 회전 복제가 맞는다.
	// 위치 고정을 끝내는 경우를 위해 마지막으로 돌린 방향도 함께 보낸다.
	if (!HasAuthority())
	{
		ServerSetMovementLockMode(NewMode, GetActorRotation().Yaw);
	}

	ApplyMovementLockMode(NewMode);
}

void AStudentCharacter::ApplyMovementLockMode(EMovementLockMode NewMode)
{
	MovementLockMode = NewMode;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!IsValid(Movement))
	{
		return;
	}

	// 이동 방향을 바라보는 동작은 아무 모드도 아닐 때만 쓴다.
	// 회전 고정은 이 값이 꺼진 것처럼 동작하고, 위치 고정은 이동 입력이 없으므로 의도치 않게 돌지 않도록 함께 끈다.
	Movement->bOrientRotationToMovement = (NewMode == EMovementLockMode::None) && bDefaultOrientRotationToMovement;

	// 위치 고정이 시작되면 이동 중이던 속도를 즉시 없앤다.
	if (NewMode == EMovementLockMode::PositionLock)
	{
		Movement->StopMovementImmediately();
	}
}

void AStudentCharacter::ServerSetMovementLockMode_Implementation(EMovementLockMode NewMode, float ActorYaw)
{
	// 위치 고정을 끝내는 순간, 오너 클라이언트가 마지막으로 돌린 방향에 맞춘다.
	// (Unreliable로 보낸 Yaw가 유실됐더라도, 이 함수는 Reliable이므로 최종 방향은 어긋나지 않는다)
	if (MovementLockMode == EMovementLockMode::PositionLock && NewMode != EMovementLockMode::PositionLock)
	{
		SetActorRotation(FRotator(0.f, ActorYaw, 0.f));
	}

	ApplyMovementLockMode(NewMode);
}

void AStudentCharacter::ServerSetLockedYaw_Implementation(float NewYaw)
{
	// 서버에서도 위치 고정 상태일 때만 받아들인다.
	if (MovementLockMode != EMovementLockMode::PositionLock)
	{
		return;
	}

	SetActorRotation(FRotator(0.f, NewYaw, 0.f));
}

void AStudentCharacter::HandleViewInfoInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(GetWorld()))
	{
		return;
	}

	ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return;
	}

	EGamePhase GamePhase = NAGameState->GetGamePhase();

	if (GamePhase != EGamePhase::Preparation && GamePhase != EGamePhase::Play)
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();
	if (!IsValid(UIManager))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("View"));

	UIManager->ShowDisguiseList();
}

void AStudentCharacter::HandleStopViewingInfoInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled())
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();
	if (!IsValid(UIManager))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Stop Viewing"));

	UIManager->HideDisguiseList();
}

void AStudentCharacter::HandleCryInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(AnimalCryingComponent))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Cry Cry"));

	// crying action
	AnimalCryingComponent->StartCrying();
}

void AStudentCharacter::HandleEatInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(AnimalEatingComponent))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Yummy"));

	// eating action
	AnimalEatingComponent->StartEating();
}

void AStudentCharacter::HandleMiniGameUpInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowUp);
}

void AStudentCharacter::HandleMiniGameDownInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowDown);
}

void AStudentCharacter::HandleMiniGameLeftInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowLeft);
}

void AStudentCharacter::HandleMiniGameRightInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowRight);
}
