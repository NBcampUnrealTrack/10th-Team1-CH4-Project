// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Core/NAPlayerController.h"
#include "Character/ProfessorAttackComponent.h"

AProfessorCharacter::AProfessorCharacter()
	: AttackCooldown(2.f)
	, XRaySightCooldown(30.f)
	, bCanAttack(true)
	, bCanXRaySight(true)
{
	if (IsValid(GetWorld()))
	{
		GetWorld()->GetTimerManager().ClearTimer(AttackTimer);
		GetWorld()->GetTimerManager().ClearTimer(XRaySightTimer);
	}

	ProfessorAttackComponent = CreateDefaultSubobject<UProfessorAttackComponent>(TEXT("ProfessorAttackComponent"));
}

void AProfessorCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(AttackAction, ETriggerEvent::Triggered, this, &AProfessorCharacter::HandleAttackInput);
		EnhancedInput->BindAction(XRaySightAction, ETriggerEvent::Triggered, this, &AProfessorCharacter::HandleXRaySightInput);
	}
}

void AProfessorCharacter::HandleAttackInput(const FInputActionValue& InValue)
{
	if (!IsValid(GetWorld()) || !IsValid(Controller) || !bCanAttack)
	{
		return;
	}

	bCanAttack = false;

	GetWorld()->GetTimerManager().SetTimer(AttackTimer, this, &AProfessorCharacter::ResetAttackCooldown, AttackCooldown, false);

	// connect attack component
	ProfessorAttackComponent->Fire();
}

void AProfessorCharacter::HandleXRaySightInput(const FInputActionValue& InValue)
{
	if (!IsValid(GetWorld()) || !IsValid(Controller) || !bCanXRaySight)
	{
		return;
	}

	bCanXRaySight = false;

	GetWorld()->GetTimerManager().SetTimer(XRaySightTimer, this, &AProfessorCharacter::ResetXRaySightCooldown, XRaySightCooldown, false);

	// connect X-ray sight component
}

void AProfessorCharacter::ResetAttackCooldown()
{
	GetWorld()->GetTimerManager().ClearTimer(AttackTimer);

	bCanAttack = true;
}

void AProfessorCharacter::ResetXRaySightCooldown()
{
	GetWorld()->GetTimerManager().ClearTimer(XRaySightTimer);

	bCanXRaySight = true;
}
