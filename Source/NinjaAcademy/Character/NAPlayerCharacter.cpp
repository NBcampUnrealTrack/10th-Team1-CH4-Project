// Copyright OneBee Studios. All rights reserved.

#include "Character/NAPlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"

ANAPlayerCharacter::ANAPlayerCharacter()
	: WalkSpeed(300.f)
	, RunSpeed(600.f)
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	GetMesh()->SetIsReplicated(true);

	SetNetUpdateFrequency(300.f);
	SetMinNetUpdateFrequency(100.f);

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
	DOREPLIFETIME(ThisClass, PlayerCapsuleHeight);
	DOREPLIFETIME(ThisClass, PlayerCapsuleRadius);
}

void ANAPlayerCharacter::SetPlayerSkeletalMesh(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius)
{
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green, TEXT("SetPlayerSkeletalMesh"));
	ServerSetPlayerSkeletalMesh(SkeletalMesh, CollisionHeight, CollisionRadius);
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
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green, TEXT("OnRep_SetPlayerSkeletalMesh"));

	if (PlayerSkeletalMesh == nullptr)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green, TEXT("nullptr"));
	}

	GetMesh()->SetSkeletalMesh(PlayerSkeletalMesh);
	// GetCapsuleComponent()->SetCapsuleHalfHeight(PlayerCapsuleHeight);
	// GetCapsuleComponent()->SetCapsuleRadius(PlayerCapsuleRadius);
}

void ANAPlayerCharacter::ServerSetPlayerSkeletalMesh_Implementation(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius)
{
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green, TEXT("ServerSetPlayerSkeletalMesh"));

	PlayerSkeletalMesh = SkeletalMesh;
	PlayerCapsuleHeight = FMath::Max(0.f, CollisionHeight);
	PlayerCapsuleRadius = FMath::Max(0.f, CollisionRadius);

	OnRep_SetPlayerSkeletalMesh();
}

void ANAPlayerCharacter::SetMaxWalkSpeed_Implementation(float InMaxWalkSpeed)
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
