// Copyright OneBee Studios. All rights reserved.

#include "Character/NAPlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Camera/CameraComponent.h"
#include "Component/NAPlayerNameComponent.h"
#include "Components/CapsuleComponent.h"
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

	SetMaxWalkSpeed(WalkSpeed);
}

void ANAPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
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

	DOREPLIFETIME(ThisClass, PlayerSkeletalMesh);
	DOREPLIFETIME(ThisClass, PlayerSkeletalMeshLocation);
	DOREPLIFETIME(ThisClass, bIsSkeletalMeshVisible);
	DOREPLIFETIME(ThisClass, PlayerAnimInstance);
	// DOREPLIFETIME(ThisClass, PlayerCapsuleSize);
	DOREPLIFETIME(ThisClass, PlayerCapsuleHeight);
	DOREPLIFETIME(ThisClass, PlayerCapsuleRadius);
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

// void ANAPlayerCharacter::SetPlayerSkeletalMesh(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius)
//{
//	ServerSetPlayerSkeletalMesh(SkeletalMesh, CollisionHeight, CollisionRadius);
// }

// void ANAPlayerCharacter::SetPlayerAnimalDisguiseData(FAnimalDisguiseData AnimalDisguiseData)
//{
//	ServerSetPlayerAnimalDisguiseData(AnimalDisguiseData);
// }

void ANAPlayerCharacter::SetPlayerSkeletalMesh(USkeletalMesh* SkeletalMesh)
{
	ServerSetPlayerSkeletalMesh(SkeletalMesh);
}

void ANAPlayerCharacter::SetPlayerSkeletalMeshLocation(FVector Location)
{
	ServerSetPlayerSkeletalMeshLocation(Location);
}

void ANAPlayerCharacter::SetPlayerCapsuleHeight(float CollisionHeight)
{
	ServerSetPlayerCapsuleHeight(CollisionHeight);
}

void ANAPlayerCharacter::SetPlayerCapsuleRadius(float CollisionRadius)
{
	ServerSetPlayerCapsuleRadius(CollisionRadius);
}

void ANAPlayerCharacter::SetPlayerSkeletalMeshVisibility(bool bIsVisible)
{
	ServerSetPlayerSkeletalMeshVisibility(bIsVisible);
}

void ANAPlayerCharacter::SetPlayerAnimInstance(UClass* AnimInstance)
{
	ServerSetPlayerAnimInstance(AnimInstance);
}

void ANAPlayerCharacter::ForceStopRunning()
{
	if (!HasAuthority())
	{
		SetMaxWalkSpeed(WalkSpeed);
	}

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ANAPlayerCharacter::OnRep_SetPlayerSkeletalMesh()
{
	GetMesh()->SetSkeletalMesh(PlayerSkeletalMesh);
}

void ANAPlayerCharacter::OnRep_SetPlayerSkeletalMeshLocation()
{
	GetMesh()->SetRelativeLocation(PlayerSkeletalMeshLocation);

	// 메시 위치 스무딩을 방지하기 위한 코드
	// BaseTranslationOffset : 생성자 시점의 Mesh 상대 위치
	// Simulated Proxy(다른 클라이언트)에서는 CharacterMovementComponent가 메시의 상대 위치를 BaseTranslationOffset을 기준으로 매 프레임 다시 계산해 덮어씀
	// GetRelativeLocation() 값은 PlayerSkeletalMeshLocation여도 실제 렌더링 위치는 이전 값으로 보임
	BaseTranslationOffset = PlayerSkeletalMeshLocation;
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

void ANAPlayerCharacter::OnRep_SetPlayerAnimInstance()
{
	GetMesh()->SetAnimInstanceClass(PlayerAnimInstance);
}

// void ANAPlayerCharacter::OnRep_SetPlayerCapsuleSize()
//{
//	GetCapsuleComponent()->SetCapsuleSize(PlayerCapsuleRadius, PlayerCapsuleHeight);
// }

void ANAPlayerCharacter::OnRep_SetPlayerCapsuleHeight()
{
	// GetCapsuleComponent()->SetCapsuleHalfHeight(PlayerCapsuleHeight);

	// Capsule Component의 Height와 Radius는 각각 재설정 시 자체적으로 값 보정이 들어감
	// InitCapsuleSize()나 SetCapsuleSize()를 통해 설정해주어야 원하는 값으로 재설정이 일어남
	// InitCapusleSize()은 생성자에서, SetCapsuleSize()는 런타임에서 사용하는 것이 알맞음
	// InitCapsuleSize()는 런타임 갱신 없이 처리하기에 런타임에 설정 시 컴포넌트와의 충돌이 발생할 수 있음
	GetCapsuleComponent()->SetCapsuleSize(PlayerCapsuleHeight, PlayerCapsuleRadius);
	NAPlayerNameComponent->SetRelativeLocation(FVector(0.f, 0.f, PlayerCapsuleHeight + NicknameOffset));
}

void ANAPlayerCharacter::OnRep_SetPlayerCapsuleRadius()
{
	GetCapsuleComponent()->SetCapsuleRadius(PlayerCapsuleRadius);
}

void ANAPlayerCharacter::ServerSetPlayerSkeletalMesh_Implementation(USkeletalMesh* SkeletalMesh)
{
	PlayerSkeletalMesh = SkeletalMesh;
	OnRep_SetPlayerSkeletalMesh();
}

void ANAPlayerCharacter::ServerSetPlayerSkeletalMeshLocation_Implementation(FVector Location)
{
	PlayerSkeletalMeshLocation = Location;
	OnRep_SetPlayerSkeletalMeshLocation();
}

void ANAPlayerCharacter::ServerSetPlayerCapsuleHeight_Implementation(float CollisionHeight)
{
	PlayerCapsuleHeight = CollisionHeight;
	OnRep_SetPlayerCapsuleHeight();
}

void ANAPlayerCharacter::ServerSetPlayerCapsuleRadius_Implementation(float CollisionRadius)
{
	PlayerCapsuleRadius = CollisionRadius;
	OnRep_SetPlayerCapsuleRadius();
}

void ANAPlayerCharacter::ServerSetPlayerSkeletalMeshVisibility_Implementation(bool bIsVisible)
{
	bIsSkeletalMeshVisible = bIsVisible;

	OnRep_SetSkeletalMeshVisibility();
}

// void ANAPlayerCharacter::ServerSetPlayerSkeletalMesh_Implementation(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius)
//{
//	PlayerSkeletalMesh = SkeletalMesh;
//	OnRep_SetPlayerSkeletalMesh();
//
//	PlayerSkeletalMeshLocation = FVector(0.f, 0.f, -CollisionHeight);
//	OnRep_SetPlayerSkeletalMeshLocation();
//
//	FString Message = FString::Printf(TEXT("Location: %f"), PlayerSkeletalMeshLocation.Z);
//	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, Message);
//
//	PlayerCapsuleRadius = CollisionRadius;
//	OnRep_SetPlayerCapsuleRadius();
//
//	PlayerCapsuleHeight = CollisionHeight;
//	OnRep_SetPlayerCapsuleHeight();
//
//	// PlayerCapsuleSize.Key = PlayerCapsuleRadius, PlayerCapsuleHeight;
//	// OnRep_SetPlayerCapsuleSize();
// }

void ANAPlayerCharacter::ServerSetPlayerAnimInstance_Implementation(UClass* AnimInstance)
{
	PlayerAnimInstance = AnimInstance;

	OnRep_SetPlayerAnimInstance();
}

void ANAPlayerCharacter::SetMaxWalkSpeed_Implementation(float InMaxWalkSpeed)
{
	if (!IsValid(GetCharacterMovement()))
	{
		return;
	}

	GetCharacterMovement()->MaxWalkSpeed = InMaxWalkSpeed;
}

// void ANAPlayerCharacter::ServerSetPlayerAnimalDisguiseData_Implementation(FAnimalDisguiseData AnimalDisguiseData)
//{
//	PlayerSkeletalMesh = AnimalDisguiseData.SkeletalMesh;
//	PlayerAnimInstance = AnimalDisguiseData.AnimClass;
//	PlayerCapsuleHeight = AnimalDisguiseData.CollisionHeight;
//	PlayerCapsuleRadius = AnimalDisguiseData.CollisionRadius;
//	PlayerSkeletalMeshLocation = GetCapsuleComponent()->GetRelativeLocation();
//	PlayerSkeletalMeshLocation.Z = -PlayerCapsuleHeight;
//
//	OnRep_SetPlayerSkeletalMesh();
//	OnRep_SetPlayerAnimInstance();
//	OnRep_SetPlayerCapsuleHeight();
//	OnRep_SetPlayerCapsuleRadius();
//	OnRep_SetPlayerSkeletalMeshLocation();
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
		SetMaxWalkSpeed(RunSpeed);
	}

	GetCharacterMovement()->MaxWalkSpeed = RunSpeed; // apply to client
}

void ANAPlayerCharacter::HandleStopRunningInput(const FInputActionValue& InValue)
{
	if (!HasAuthority())
	{
		SetMaxWalkSpeed(WalkSpeed);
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
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("Controller not exist"));

		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("PlayerController not exist"));

		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("LocalPlayer not exist"));

		return;
	}

	UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();
	if (!IsValid(UIManager))
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("UIManager not exist"));
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("Handle Exit Input"));

	UIManager->ShowEscMenu();
}

void ANAPlayerCharacter::MulticastPlayHitEffects_Implementation(const FVector& HitImpactLocation) const
{
	if (HitParticleSystem)
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, HitParticleSystem, HitImpactLocation, GetActorRotation());
	}
}
