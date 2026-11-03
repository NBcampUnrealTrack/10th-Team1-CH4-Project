// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Component/InteractionComponent.h"
#include "Core/NAPlayerController.h"
#include "Manager/DisguiseManager.h"

AStudentCharacter::AStudentCharacter()
{
	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));
}

void AStudentCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AStudentCharacter::HandleDisguiseInput);
	}
}

void AStudentCharacter::EnablePawn()
{
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);
}

void AStudentCharacter::DisablePawn()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
}

void AStudentCharacter::HandleDisguiseInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller) || !IsValid(InteractionComponent))
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (!IsValid(PlayerController))
	{
		return;
	}

	// return if diguise button is not activated

	AActor* TargetActor = InteractionComponent->GetInteractiveActor();
	if (!IsValid(TargetActor))
	{
		return;
	}

	UDisguiseManager* DisguiseManager = GetGameInstance()->GetSubsystem<UDisguiseManager>();
	if (!IsValid(DisguiseManager))
	{
		return;
	}

	DisguiseManager->Disguise(PlayerController, TargetActor);
}
