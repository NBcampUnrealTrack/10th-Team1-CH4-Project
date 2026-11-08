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

ANAPlayerCharacter::ANAPlayerCharacter()
	: WalkSpeed(300.f)
	, RunSpeed(600.f)
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;

	NAPlayerNameComponent = CreateDefaultSubobject<UNAPlayerNameComponent>(TEXT("NAPlayer Name Component"));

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

		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
}

void ANAPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, PlayerSkeletalMesh);
	DOREPLIFETIME(ThisClass, bIsSkeletalMeshVisible);
	DOREPLIFETIME(ThisClass, PlayerAnimInstance);
	DOREPLIFETIME(ThisClass, PlayerCapsuleHeight);
	DOREPLIFETIME(ThisClass, PlayerCapsuleRadius);
	DOREPLIFETIME(ThisClass, PlayerSkeletalMeshLocation);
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

void ANAPlayerCharacter::SetPlayerSkeletalMesh(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius)
{
	ServerSetPlayerSkeletalMesh(SkeletalMesh, CollisionHeight, CollisionRadius);
}

void ANAPlayerCharacter::SetPlayerAnimalDisguiseData(FAnimalDisguiseData AnimalDisguiseData)
{
	ServerSetPlayerAnimalDisguiseData(AnimalDisguiseData);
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
	/*FString Message = FString::Printf(TEXT("Location: %f"), PlayerSkeletalMeshLocation.Z);
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, Message);*/

	GetMesh()->SetRelativeLocation(PlayerSkeletalMeshLocation);
}

void ANAPlayerCharacter::OnRep_SetSkeletalMeshVisibility()
{
	GetMesh()->SetVisibility(bIsSkeletalMeshVisible, true);
}

void ANAPlayerCharacter::OnRep_SetPlayerAnimInstance()
{
	GetMesh()->SetAnimInstanceClass(PlayerAnimInstance);
}

void ANAPlayerCharacter::OnRep_SetPlayerCapsuleSize()
{
	GetCapsuleComponent()->SetCapsuleSize(PlayerCapsuleRadius, PlayerCapsuleHeight);
}

void ANAPlayerCharacter::OnRep_SetPlayerCapsuleHeight()
{
	GetCapsuleComponent()->SetCapsuleHalfHeight(PlayerCapsuleHeight);
}

void ANAPlayerCharacter::OnRep_SetPlayerCapsuleRadius()
{
	GetCapsuleComponent()->SetCapsuleRadius(PlayerCapsuleRadius);
}

void ANAPlayerCharacter::ServerSetPlayerSkeletalMeshVisibility_Implementation(bool bIsVisible)
{
	bIsSkeletalMeshVisible = bIsVisible;

	OnRep_SetSkeletalMeshVisibility();
}

void ANAPlayerCharacter::ServerSetPlayerSkeletalMesh_Implementation(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius)
{
	PlayerCapsuleRadius = CollisionRadius;
	// OnRep_SetPlayerCapsuleRadius();

	PlayerCapsuleHeight = CollisionHeight;
	// OnRep_SetPlayerCapsuleHeight();

	OnRep_SetPlayerCapsuleSize();

	PlayerSkeletalMeshLocation = FVector::Zero();

	FString Message = FString::Printf(TEXT("Location: %f"), PlayerSkeletalMeshLocation.Z);
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, Message);

	PlayerSkeletalMeshLocation.Z -= PlayerCapsuleHeight;

	OnRep_SetPlayerSkeletalMeshLocation();

	PlayerSkeletalMesh = SkeletalMesh;
	OnRep_SetPlayerSkeletalMesh();
}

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

void ANAPlayerCharacter::ServerSetPlayerAnimalDisguiseData_Implementation(FAnimalDisguiseData AnimalDisguiseData)
{
	PlayerSkeletalMesh = AnimalDisguiseData.SkeletalMesh;
	PlayerAnimInstance = AnimalDisguiseData.AnimClass;
	PlayerCapsuleHeight = AnimalDisguiseData.CollisionHeight;
	PlayerCapsuleRadius = AnimalDisguiseData.CollisionRadius;
	PlayerSkeletalMeshLocation = GetCapsuleComponent()->GetRelativeLocation();
	PlayerSkeletalMeshLocation.Z = -PlayerCapsuleHeight;

	OnRep_SetPlayerSkeletalMesh();
	OnRep_SetPlayerAnimInstance();
	OnRep_SetPlayerCapsuleHeight();
	OnRep_SetPlayerCapsuleRadius();
	OnRep_SetPlayerSkeletalMeshLocation();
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

void ANAPlayerCharacter::MulticastPlayHitEffects_Implementation(const FVector& HitImpactLocation) const
{
	if (HitParticleSystem)
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, HitParticleSystem, HitImpactLocation, GetActorRotation());
	}
}
