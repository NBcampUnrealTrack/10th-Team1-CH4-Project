// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "NinjaAcademy.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalHiComponent.h"
#include "Character/NACharacterMovementComponent.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/DisguiseComponent.h"
#include "Component/InteractionComponent.h"
#include "Component/NAPlayerNameComponent.h"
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

AStudentCharacter::AStudentCharacter()
{
	DisguiseStaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disguise Static Mesh"));
	DisguiseStaticMeshComponent->SetupAttachment(GetRootComponent());
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_WorldDynamic);

	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));
	DisguiseComponent = CreateDefaultSubobject<UDisguiseComponent>(TEXT("Disguise Component"));
	StudentMinigameComponent = CreateDefaultSubobject<UStudentMinigameComponent>(TEXT("Student Minigame Component"));
	AnimalCryingComponent = CreateDefaultSubobject<UAnimalCryingComponent>(TEXT("Animal Crying Component"));

	AnimalHiComponent = CreateDefaultSubobject<UAnimalHiComponent>(TEXT("Animal Hi Component"));

	if (IsValid(GetMesh()))
	{
		GetMesh()->SetCollisionObjectType(ECC_Pawn);
	}
}

void AStudentCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 이동 고정을 해제할 때 되돌릴 기본값
	bDefaultOrientRotationToMovement = GetCharacterMovement()->bOrientRotationToMovement;

	DisguiseStaticMeshComponent->SetStaticMesh(DisguiseStaticMesh);
	DisguiseStaticMeshComponent->SetRelativeLocation(FVector(0.f, 0.f, -PlayerCapsuleHeight));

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
		EnhancedInput->BindAction(HiAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleHiInput);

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

void AStudentCharacter::MoveToDisguiseLocation(const FVector& NewLocation, const FRotator& NewRotation)
{
	// 서버 보정을 기다리지 않고 바로 옮김 (안 그러면 옛 위치에서 변신했다가 잠시 뒤 끌려감)
	SetActorLocationAndRotation(NewLocation, NewRotation);
	ServerMoveToDisguiseLocation(NewLocation, NewRotation);
}

void AStudentCharacter::ServerMoveToDisguiseLocation_Implementation(FVector NewLocation, FRotator NewRotation)
{
	// 변신 자리 찾기는 최대 100cm까지 → 그보다 훨씬 먼 요청은 무시 (순간이동 악용 방지)
	if (FVector::Dist2D(GetActorLocation(), NewLocation) > 300.f)
	{
		return;
	}

	SetActorLocationAndRotation(NewLocation, NewRotation);
}

void AStudentCharacter::SetPlayerAnimalComponent(UAnimMontage* CryMontage, UAnimMontage* HiMontage, USoundBase* CrySound)
{
	ServerSetPlayerAnimalComponent(CryMontage, HiMontage, CrySound);
}

void AStudentCharacter::OnHitByShuriken()
{
	if (HasAuthority() == false || IsEliminated() == true)
	{
		return;
	}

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

bool AStudentCharacter::IsEliminated() const
{
	const ANAPlayerState* NAPS = GetPlayerState<ANAPlayerState>();
	return !IsValid(NAPS) || NAPS->IsAlive() == false;
}

void AStudentCharacter::MulticastDisableStudent_Implementation()
{
	// 미니게임 도중 탈락한 경우, 로컬 플레이어의 미니게임 UI와 타이머를 정리한다.
	// 서버에서는 진행 중인 미니게임 세션도 판정 없이 정리된다. 그 외 머신(다른 플레이어)에서는 바로 반환한다.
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
	if (!IsValid(DisguiseStaticMeshComponent) || !IsValid(NAPlayerNameComponent))
	{
		return;
	}

	DisguiseStaticMeshComponent->SetStaticMesh(DisguiseStaticMesh);
	DisguiseStaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_WorldDynamic);
	DisguiseStaticMeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
	DisguiseStaticMeshComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	DisguiseStaticMeshComponent->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_Yes;
}

void AStudentCharacter::ServerSetPlayerObjectDisguiseData_Implementation(FObjectDisguiseData ObjectDisguiseData)
{
	DisguiseStaticMesh = ObjectDisguiseData.StaticMesh;

	OnRep_SetDisguiseStaticMesh();
}

void AStudentCharacter::ServerSetPlayerAnimalComponent_Implementation(UAnimMontage* CryMontage, UAnimMontage* HiMontage, USoundBase* CrySound)
{
	AnimalCryingComponent->SetMontage(CryMontage);
	AnimalCryingComponent->SetSound(CrySound);
	AnimalHiComponent->SetMontage(HiMontage);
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
	// 회전은 여기서 직접 돌리지 않는다. 이동 컴포넌트가 입력을 이동 데이터에 실어 서버로 보내고,
	// 서버와 클라이언트가 같은 입력으로 같은 회전을 계산한다. (예측, 이동 합치기, 변신 메시 충돌 검사까지 같은 경로)
	if (UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(GetCharacterMovement()))
	{
		NAMovement->SetPositionLockTurnInput(InValue.Get<FVector2D>().Y);
	}
}

bool AStudentCharacter::CanJumpInternal_Implementation() const
{
	// 서버도 이동마다 이동 데이터로 받은 위치 고정 상태로 판단하므로, 클라이언트와 같은 결과가 나온다.
	const UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(GetCharacterMovement());
	if (NAMovement != nullptr && NAMovement->IsPositionLocked())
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
	// 서버도 같은 모드여야 회전 고정(이동 방향을 바라보는 동작을 끄는 것)이 맞는다.
	// 위치 고정은 이동 데이터로 전달되므로 이 RPC에 의존하지 않는다.
	if (!HasAuthority())
	{
		ServerSetMovementLockMode(NewMode);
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
	// 회전 고정은 이 값이 꺼진 것처럼 동작하고, 위치 고정은 이동 컴포넌트가 직접 회전하므로 함께 끈다.
	Movement->bOrientRotationToMovement = (NewMode == EMovementLockMode::None) && bDefaultOrientRotationToMovement;

	// 위치 고정 여부를 이동 컴포넌트에 알린다. (이동 컴포넌트가 이동마다 서버로 보내고, 시작 순간의 속도도 없앤다)
	if (UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(Movement))
	{
		NAMovement->SetWantsPositionLock(NewMode == EMovementLockMode::PositionLock);
	}
}

void AStudentCharacter::ServerSetMovementLockMode_Implementation(EMovementLockMode NewMode)
{
	ApplyMovementLockMode(NewMode);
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

void AStudentCharacter::HandleHiInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(AnimalHiComponent))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Yummy"));

	// hi action
	AnimalHiComponent->StartHi();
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
