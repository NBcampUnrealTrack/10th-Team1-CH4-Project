// Copyright OneBee Studios. All rights reserved.

#include "Character/NAPlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

ANAPlayerCharacter::ANAPlayerCharacter()
	: WalkSpeed(300.f)
	, RunSpeed(600.f)
{
	PrimaryActorTick.bCanEverTick = true;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->TargetArmLength = 300.f;
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->SetupAttachment(GetRootComponent());

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->bUsePawnControlRotation = false;
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	if (IsValid(GetCharacterMovement()))
	{
		MovementComponent->MaxWalkSpeed = WalkSpeed;
	}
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

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleMoveInput);

		EnhancedInput->BindAction(RunAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleRunInput);
		EnhancedInput->BindAction(RunAction, ETriggerEvent::Completed, this, &ANAPlayerCharacter::HandleStopRunningInput);

		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleLookInput);

		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
}

void ANAPlayerCharacter::ForceStopRunning()
{
	FInputActionValue IAValue;
	HandleStopRunningInput(IAValue);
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
	if (!IsValid(Controller))
	{
		return;
	}

	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	if (!IsValid(GetCharacterMovement()))
	{
		return;
	}

	MovementComponent->MaxWalkSpeed = RunSpeed;
}

void ANAPlayerCharacter::HandleStopRunningInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
	{
		return;
	}

	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	if (!IsValid(GetCharacterMovement()))
	{
		return;
	}

	MovementComponent->MaxWalkSpeed = WalkSpeed;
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
