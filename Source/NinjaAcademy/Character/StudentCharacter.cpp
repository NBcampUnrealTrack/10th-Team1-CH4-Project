// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Component/InteractionComponent.h"

AStudentCharacter::AStudentCharacter()
{
	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));
}

void AStudentCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AStudentCharacter::HandleDisguiseInput);
	}
}

void AStudentCharacter::HandleDisguiseInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller) || !IsValid(InteractionComponent))
	{
		return;
	}

	// return if diguise button is not activated

	AActor* TargetActor = InteractionComponent->GetInteractiveActor();
	if (!IsValid(TargetActor))
	{
		return;
	}

	// disguise logic
}
