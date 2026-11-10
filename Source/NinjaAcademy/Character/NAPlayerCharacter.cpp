// Copyright OneBee Studios. All rights reserved.

#include "Character/NAPlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Camera/CameraComponent.h"
#include "Component/NAPlayerNameComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/NAPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UI/NAUIManagerSubsystem.h"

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

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->TargetArmLength = 300.f;
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->SetupAttachment(GetRootComponent());

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->bUsePawnControlRotation = false;
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	ServerSetMaxWalkSpeed(WalkSpeed);
}

void ANAPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	SetNicknameVisibility();

	/*ANAPlayerState* NAPlayerState = GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	ERoleType RoleType = NAPlayerState->GetRoleType();

	if (RoleType == ERoleType::Student)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("Student"));
	}*/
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

	// DOREPLIFETIME(ThisClass, bIsNicknameVisible);
}

void ANAPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	SetNicknameVisibility();
}

void ANAPlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	SetNicknameVisibility(); // 리슨 서버 호스트용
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

void ANAPlayerCharacter::SetNicknameVisibility()
{
	// GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("SetNicknameVisibility"));

	// if (!IsValid(NAPlayerNameComponent))
	//{
	//	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("NAPlayerNameComponent not exist"));
	//	return;
	// }

	// APlayerController* LocalPlayerController = GetWorld()->GetFirstPlayerController();
	// if (!IsValid(LocalPlayerController) || !LocalPlayerController->IsLocalController())
	//{
	//	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("LocalPlayerController not exist"));
	//	return;
	// }

	// ANAPlayerState* LocalNAPlayerState = LocalPlayerController->GetPlayerState<ANAPlayerState>();
	// if (!IsValid(LocalNAPlayerState))
	//{
	//	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("LocalNAPlayerState not exist"));
	//	return;
	// }

	// ANAPlayerState* NAPlayerState = GetPlayerState<ANAPlayerState>();
	// if (!IsValid(NAPlayerState))
	//{
	//	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("NAPlayerState not exist"));
	//	return;
	// }

	// ERoleType LocalRoleType = LocalNAPlayerState->GetRoleType();
	// ERoleType RoleType = NAPlayerState->GetRoleType();
	// bool bIsNicknameVisible;

	// if (RoleType == ERoleType::Student && LocalRoleType == ERoleType::Professor)
	//{
	//	// GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("I'm Student, You're Professor"));
	//	bIsNicknameVisible = false;
	// }
	// else
	//{
	//	// GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("I'm Professor, You're Student"));
	//	bIsNicknameVisible = true;
	// }

	// NAPlayerNameComponent->SetVisibility(bIsNicknameVisible);

	///*if (!HasAuthority())
	//{
	//	OnRep_SetNicknameVisibility();
	//}

	// ServerSetNicknameVisibility(bIsNicknameVisible);*/

	if (!IsValid(NAPlayerNameComponent))
		return;

	const APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
	if (!IsValid(LocalPC) || !LocalPC->IsLocalController())
		return;

	const ANAPlayerState* LocalPS = LocalPC->GetPlayerState<ANAPlayerState>();
	const ANAPlayerState* OwnerPS = GetPlayerState<ANAPlayerState>();
	if (!IsValid(LocalPS) || !IsValid(OwnerPS))
		return;

	const bool bHide = LocalPS->GetRoleType() == ERoleType::Professor && OwnerPS->GetRoleType() == ERoleType::Student;

	NAPlayerNameComponent->SetHiddenInGame(bHide);
}

void ANAPlayerCharacter::ForceStopRunning()
{
	if (!HasAuthority())
	{
		ServerSetMaxWalkSpeed(WalkSpeed);
	}

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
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
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, CameraCollisionResponse);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, PawnCollisionResponse);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, VisibilityCollisionResponse);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, CameraCollisionResponse);
}

// void ANAPlayerCharacter::OnRep_SetNicknameVisibility()
//{
//	if (!IsValid(NAPlayerNameComponent))
//	{
//		return;
//	}
//
//	NAPlayerNameComponent->SetVisibility(bIsNicknameVisible);
// }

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

// void ANAPlayerCharacter::ServerSetNicknameVisibility_Implementation(bool bIsVisible)
//{
//	if (!IsValid(NAPlayerNameComponent))
//	{
//		return;
//	}
//
//	if (bIsNicknameVisible == bIsVisible)
//	{
//		return;
//	}
//
//	OnRep_SetNicknameVisibility();
// }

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
