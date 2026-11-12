// Copyright OneBee Studios. All rights reserved.

#include "Character/NAPlayerCharacter.h"

#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Camera/CameraComponent.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Component/NAPlayerNameComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/GameEventManager.h"
#include "Net/UnrealNetwork.h"
#include "UI/NAUIManagerSubsystem.h"

namespace
{
bool IsOppositeRole(const ANAPlayerCharacter* A, const ANAPlayerCharacter* B)
{
	return (A->IsA<AStudentCharacter>() && B->IsA<AProfessorCharacter>() || A->IsA<AProfessorCharacter>() && B->IsA<AStudentCharacter>());
}
bool IsPreparation(const UWorld* World)
{
	ANAGameState* NAGameState = World->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return false;
	}

	if (NAGameState->GetGamePhase() != EGamePhase::Preparation)
	{
		return false;
	}

	return true;
}
ERoleType GetRoleOf(const ANAPlayerCharacter* Character)
{
	if (Character->IsA<AStudentCharacter>())
	{
		return ERoleType::Student;
	}

	if (Character->IsA<AProfessorCharacter>())
	{
		return ERoleType::Professor;
	}

	return ERoleType::None;
}
} // namespace

ANAPlayerCharacter::ANAPlayerCharacter()
	: WalkSpeed(300.f)
	, RunSpeed(600.f)
	, NicknameOffset(10.f)
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;

	PlayerSkeletalMeshLocation = GetMesh()->GetRelativeLocation();
	PlayerCapsuleHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	PlayerCapsuleRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();

	NAPlayerNameComponent = CreateDefaultSubobject<UNAPlayerNameComponent>(TEXT("NAPlayer Name Component"));
	NAPlayerNameComponent->SetupAttachment(GetRootComponent());
	NAPlayerNameComponent->SetRelativeLocation(FVector(0.f, 0.f, PlayerCapsuleHeight + NicknameOffset));
	NAPlayerNameComponent->SetHiddenInGame(false);
	NAPlayerNameComponent->SetVisibility(true);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->TargetArmLength = 300.f;
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->SetupAttachment(GetRootComponent());

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->bUsePawnControlRotation = false;
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
}

void ANAPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(GetGameInstance()))
	{
		UGameEventManager* GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();
		if (IsValid(GameEventManager))
		{
			GameEventManager->OnGamePhaseUpdated.AddUObject(this, &ANAPlayerCharacter::OnGamePhaseUpdated);
		}
	}

	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	StartLocation = GetActorLocation();

	// RefreshNicknameVisibility();
	SetCharacterVisibility();
}

void ANAPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANAPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleMoveInput);

		EnhancedInput->BindAction(RunAction, ETriggerEvent::Started, this, &ANAPlayerCharacter::HandleRunInput);
		EnhancedInput->BindAction(RunAction, ETriggerEvent::Completed, this, &ANAPlayerCharacter::HandleStopRunningInput);
		EnhancedInput->BindAction(RunAction, ETriggerEvent::Canceled, this, &ANAPlayerCharacter::HandleStopRunningInput);

		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleLookInput);

		EnhancedInput->BindAction(ExitAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleExitInput);

		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
}

void ANAPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, bIsSkeletalMeshVisible);
	DOREPLIFETIME(ThisClass, PlayerSkeletalMesh);
	DOREPLIFETIME(ThisClass, PlayerSkeletalMeshLocation);
	DOREPLIFETIME(ThisClass, PlayerAnimInstance);
	DOREPLIFETIME(ThisClass, PlayerCapsuleHeight);
	DOREPLIFETIME(ThisClass, PlayerCapsuleRadius);
}

void ANAPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// RefreshNicknameVisibility();
	SetCharacterVisibility();
}

void ANAPlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// RefreshNicknameVisibility(); // 리슨 서버 호스트용
	SetCharacterVisibility();

	/*GetWorldTimerManager().SetTimerForNextTick(this, &ANAPlayerCharacter::SetCharacterVisibility);*/
}

void ANAPlayerCharacter::SetActorComponentSetting()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (IsValid(NAPlayerNameComponent))
	{
		APlayerController* PlayerController = Cast<APlayerController>(GetController());
		if (IsValid(PlayerController))
		{
			NAPlayerNameComponent->SetOwnerPlayer(PlayerController->GetLocalPlayer());
		}
	}
}

void ANAPlayerCharacter::SetPlayerSkeletalMeshVisibility(bool bIsVisible)
{
	ServerSetPlayerSkeletalMeshVisibility(bIsVisible);
}

void ANAPlayerCharacter::SetPlayerAnimalDisguiseData(FAnimalDisguiseData AnimalDisguiseData)
{
	ServerSetPlayerAnimalDisguiseData(AnimalDisguiseData);
}

void ANAPlayerCharacter::RefreshNicknameVisibility()
{
	if (!IsValid(GetWorld()) || !IsValid(NAPlayerNameComponent))
	{
		return;
	}

	ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return;
	}

	EGamePhase GamePhase = NAGameState->GetGamePhase();
	if (GamePhase == EGamePhase::Lobby)
	{
		return;
	}

	const ANAPlayerState* ViewerPlayerState = ANAPlayerState::GetLocalViewerPlayerState(GetWorld());
	const ANAPlayerState* TargetPlayerState = GetPlayerState<ANAPlayerState>();
	if (!IsValid(ViewerPlayerState) || !IsValid(TargetPlayerState))
	{
		// 아직 준비 전
		// 이후 OnRep_PlayerState, PlayerController::OnRep_PlayerState, OnPlayerRoleTypeUpdated Broadcast에서 다시 호출됨
		return;
	}

	const bool bIsHidden = ANAPlayerState::ShouldHideNickname(ViewerPlayerState->GetRoleType(), TargetPlayerState->GetRoleType()) || IsSeparatedFromLocalViewer();

	NAPlayerNameComponent->SetHiddenInGame(bIsHidden);
}

void ANAPlayerCharacter::SetCharacterVisibility()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	bool bIsPreparation = true;
	EGamePhase GamePhase = EGamePhase::None;

	ANAGameState* NAGameState = World->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		bIsPreparation = false;
	}
	else
	{
		GamePhase = NAGameState->GetGamePhase();
		if (GamePhase != EGamePhase::Preparation)
		{
			bIsPreparation = false;
		}
	}

	for (TActorIterator<ANAPlayerCharacter> It(World); It; ++It)
	{
		ANAPlayerCharacter* OtherCharacter = *It;
		if (OtherCharacter == this || !IsOppositeRole(this, OtherCharacter))
		{
			continue;
		}

		// 양방향 충돌 무시 설정. 액터 단위여서 Capsule, Mesh, DisguiseStaticMesh 전부 포함
		GetCapsuleComponent()->IgnoreActorWhenMoving(OtherCharacter, bIsPreparation);
		OtherCharacter->GetCapsuleComponent()->IgnoreActorWhenMoving(this, bIsPreparation);
	}

	bool bIsHidden = IsSeparatedFromLocalViewer();
	if (bIsHidden)
	{
		TInlineComponentArray<UPrimitiveComponent*> Primitives(this);
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			// 닉네임은 RefreshNicknameVisibility()에서 관리
			// 원래 hidden이 기본값인 컴포넌트는 설정 안 함
			if (Primitive == NAPlayerNameComponent || Primitive->bHiddenInGame)
			{
				continue;
			}

			Primitive->SetHiddenInGame(true);
			ComponentsHiddenByPreparation.Add(Primitive);
		}
	}
	else
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& Hidden : ComponentsHiddenByPreparation)
		{
			if (UPrimitiveComponent* Primitive = Hidden.Get())
			{
				Primitive->SetHiddenInGame(false);
			}
		}

		ComponentsHiddenByPreparation.Reset();
	}

	RefreshNicknameVisibility();

	/*ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return;
	}

	EGamePhase GamePhase = NAGameState->GetGamePhase();
	if (GamePhase != EGamePhase::Preparation)
	{
		return;
	}

	const APlayerController* LocalPlayerController = GetWorld()->GetFirstPlayerController();
	if (!IsValid(LocalPlayerController) || !LocalPlayerController->IsLocalController())
	{
		return;
	}

	const ANAPlayerState* LocalNAPlayerState = LocalPlayerController->GetPlayerState<ANAPlayerState>();
	const ANAPlayerState* OwnerNAPlayerState = GetPlayerState<ANAPlayerState>();
	if (!IsValid(LocalNAPlayerState) || !IsValid(OwnerNAPlayerState))
	{
		return;
	}

	const bool bIsVisible = LocalNAPlayerState->GetRoleType() == OwnerNAPlayerState->GetRoleType();

	if (bIsVisible)
	{
		EnablePawn();
	}
	else
	{
		DisablePawn();
	}*/
}

void ANAPlayerCharacter::ResetCharacterVisibility()
{
	/*if (!IsValid(GetWorld()))
	{
		return;
	}

	for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
	{
		It->EnablePawn();
	}*/

	EnablePawn();
}

bool ANAPlayerCharacter::IsSeparatedFromLocalViewer() const
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	if (IsLocallyControlled() || !IsPreparation(World))
	{
		return false;
	}

	const ANAPlayerState* Viewer = ANAPlayerState::GetLocalViewerPlayerState(World);
	if (!IsValid(Viewer))
	{
		return true; // 뷰어 역할 미확정 → 일단 숨김. 확정되면 PC::OnRep_PlayerState가 재계산
	}

	const ERoleType ViewerRole = Viewer->GetRoleType();
	const ERoleType MyRole = GetRoleOf(this);

	// 어느 쪽이든 None이면 false → 같은 역할이나 역할 미지정을 숨기지 않음
	return (ViewerRole == ERoleType::Student && MyRole == ERoleType::Professor) || (ViewerRole == ERoleType::Professor && MyRole == ERoleType::Student);

	/*APawn* OtherPawn = Viewer->GetPawn();
	if (!IsValid(OtherPawn))
	{
		return true;
	}

	ANAPlayerCharacter* OtherCharacter = Cast<ANAPlayerCharacter>(OtherPawn);
	if (!IsValid(OtherCharacter))
	{
		return true;
	}

	return IsOppositeRole(this, OtherCharacter);*/
}

void ANAPlayerCharacter::ForceStopRunning()
{
	if (!HasAuthority())
	{
		ServerSetMaxWalkSpeed(WalkSpeed);
	}

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ANAPlayerCharacter::ReturnToStartPoint()
{
	SetActorLocation(StartLocation);
}

void ANAPlayerCharacter::EnablePawn()
{
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);

	/*GetMesh()->SetHiddenInGame(false, true);
	NAPlayerNameComponent->SetHiddenInGame(false);*/
}

void ANAPlayerCharacter::DisablePawn()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);

	/*GetMesh()->SetHiddenInGame(true, true);
	NAPlayerNameComponent->SetHiddenInGame(true);*/
}

void ANAPlayerCharacter::OnGamePhaseUpdated(EGamePhase GamePhase)
{
	if (GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play)
	{
		SetCharacterVisibility();
	}
}

void ANAPlayerCharacter::OnRep_SetPlayerSkeletalMesh()
{
	GetMesh()->SetSkeletalMesh(PlayerSkeletalMesh);

	// Capsule Component의 Height와 Radius는 각각 재설정 시 자체적으로 값 보정이 들어감
	// InitCapsuleSize()나 SetCapsuleSize()를 통해 설정해주어야 원하는 값으로 재설정이 일어남
	// InitCapusleSize()은 생성자에서, SetCapsuleSize()는 런타임에서 사용하는 것이 알맞음
	// InitCapsuleSize()는 런타임 갱신 없이 처리하기에 런타임에 설정 시 컴포넌트와의 충돌이 발생할 수 있음
	GetCapsuleComponent()->SetCapsuleSize(PlayerCapsuleRadius, PlayerCapsuleHeight);
	NAPlayerNameComponent->SetRelativeLocation(FVector(0.f, 0.f, PlayerCapsuleHeight + NicknameOffset));

	GetMesh()->SetRelativeLocation(PlayerSkeletalMeshLocation);

	// 메시 위치 스무딩을 방지하기 위한 코드
	// BaseTranslationOffset : 생성자 시점의 Mesh 상대 위치
	// Simulated Proxy(다른 클라이언트)에서는 CharacterMovementComponent가 메시의 상대 위치를 BaseTranslationOffset을 기준으로 매 프레임 다시 계산해 덮어씀
	// GetRelativeLocation() 값은 PlayerSkeletalMeshLocation여도 실제 렌더링 위치는 이전 값으로 보임
	BaseTranslationOffset = PlayerSkeletalMeshLocation;

	GetMesh()->SetAnimInstanceClass(PlayerAnimInstance);
}

void ANAPlayerCharacter::OnRep_SetSkeletalMeshVisibility()
{
	GetMesh()->SetVisibility(bIsSkeletalMeshVisible, true);

	ECollisionResponse PawnCollisionResponse = bIsSkeletalMeshVisible ? ECollisionResponse::ECR_Block : ECollisionResponse::ECR_Ignore;
	ECollisionResponse VisibilityCollisionResponse = bIsSkeletalMeshVisible ? ECollisionResponse::ECR_Block : ECollisionResponse::ECR_Ignore;
	ECollisionResponse CameraCollisionResponse = bIsSkeletalMeshVisible ? ECollisionResponse::ECR_Block : ECollisionResponse::ECR_Ignore;
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, PawnCollisionResponse);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, VisibilityCollisionResponse);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, PawnCollisionResponse);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, VisibilityCollisionResponse);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECR_Ignore);
}

void ANAPlayerCharacter::ServerSetPlayerSkeletalMeshVisibility_Implementation(bool bIsVisible)
{
	bIsSkeletalMeshVisible = bIsVisible;
	OnRep_SetSkeletalMeshVisibility();
}

void ANAPlayerCharacter::ServerSetPlayerAnimalDisguiseData_Implementation(FAnimalDisguiseData AnimalDisguiseData)
{
	PlayerSkeletalMesh = AnimalDisguiseData.SkeletalMesh;
	PlayerCapsuleHeight = AnimalDisguiseData.CollisionHeight;
	PlayerCapsuleRadius = AnimalDisguiseData.CollisionRadius;
	PlayerSkeletalMeshLocation = AnimalDisguiseData.SkeletalMeshLocation;
	PlayerAnimInstance = AnimalDisguiseData.AnimClass;

	OnRep_SetPlayerSkeletalMesh();
}

void ANAPlayerCharacter::ServerSetMaxWalkSpeed_Implementation(float InMaxWalkSpeed)
{
	if (!IsValid(GetCharacterMovement()))
	{
		return;
	}

	GetCharacterMovement()->MaxWalkSpeed = InMaxWalkSpeed;
}

void ANAPlayerCharacter::HandleMoveInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
	{
		return;
	}

	const FVector2D MoveInput = InValue.Get<FVector2D>();

	const FRotator ControlRotation = Controller->GetControlRotation();
	const FRotator ControlYawRotation(0.0f, ControlRotation.Yaw, 0.0f);

	const FVector ForwardDirection = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, MoveInput.X);
	AddMovementInput(RightDirection, MoveInput.Y);
}

void ANAPlayerCharacter::HandleRunInput(const FInputActionValue& InValue)
{
	if (!HasAuthority()) // RPC call if client
	{
		ServerSetMaxWalkSpeed(RunSpeed);
	}

	GetCharacterMovement()->MaxWalkSpeed = RunSpeed; // apply to client
}

void ANAPlayerCharacter::HandleStopRunningInput(const FInputActionValue& InValue)
{
	if (!HasAuthority())
	{
		ServerSetMaxWalkSpeed(WalkSpeed);
	}

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ANAPlayerCharacter::HandleLookInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
	{
		return;
	}

	const FVector2D LookInput = InValue.Get<FVector2D>();

	AddControllerYawInput(LookInput.X);
	AddControllerPitchInput(LookInput.Y);
}

void ANAPlayerCharacter::HandleExitInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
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

	UIManager->ShowEscMenu();
}

void ANAPlayerCharacter::MulticastPlayHitEffects_Implementation(const FVector& HitImpactLocation) const
{
	if (HitParticleSystem)
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, HitParticleSystem, HitImpactLocation, GetActorRotation());
	}
}
