// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Character/ProfessorAttackComponent.h"
#include "Character/ProfessorByakuganComponent.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Manager/GameEventManager.h"

AProfessorCharacter::AProfessorCharacter()
	: AttackCooldown(1.f)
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
	ProfessorByakuganComponent = CreateDefaultSubobject<UProfessorByakuganComponent>(TEXT("ProfessorByakuganComponent"));
}

void AProfessorCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (!IsValid(GetGameInstance()))
	{
		return;
	}

	UGameEventManager* GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();
	if (!IsValid(GameEventManager))
	{
		return;
	}

	GameEventManager->OnPlayerAliveStateUpdated.AddUObject(this, &AProfessorCharacter::OnStudentAliveChanged);
}

void AProfessorCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(AttackAction, ETriggerEvent::Triggered, this, &AProfessorCharacter::HandleAttackInput);
		EnhancedInput->BindAction(XRaySightAction, ETriggerEvent::Triggered, this, &AProfessorCharacter::HandleXRaySightInput);

		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Started, this, &AProfessorCharacter::HandleViewInfoInput);
		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Completed, this, &AProfessorCharacter::HandleStopViewingInfoInput);
		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Canceled, this, &AProfessorCharacter::HandleStopViewingInfoInput);

		EnhancedInput->BindAction(ActivateHighlightInput, ETriggerEvent::Started, this, &AProfessorCharacter::ActivateXRay);
		EnhancedInput->BindAction(DeactivateHighlightInput, ETriggerEvent::Started, this, &AProfessorCharacter::DeactivateXRay);
	}
}

void AProfessorCharacter::HandleAttackInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(GetWorld()) || !bCanAttack)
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
	if (!IsLocallyControlled() || !IsValid(GetWorld()) || !bCanXRaySight)
	{
		return;
	}

	bCanXRaySight = false;

	GetWorld()->GetTimerManager().SetTimer(XRaySightTimer, this, &AProfessorCharacter::ResetXRaySightCooldown, XRaySightCooldown, false);

	// connect X-ray sight component
	ProfessorByakuganComponent->ActivateByakuganSkill();
}

void AProfessorCharacter::HandleViewInfoInput(const FInputActionValue& InValue)
{
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("View"));

	ANAPlayerState* NAPlayerState = GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	int32 Score = NAPlayerState->GetProfessorScore();
	FString Message = FString::Printf(TEXT("Current Professor Score : %d"), Score);
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, Message);
}

void AProfessorCharacter::HandleStopViewingInfoInput(const FInputActionValue& InValue)
{
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Stop Viewing"));
}

void AProfessorCharacter::ActivateXRay(const FInputActionValue& InValue)
{
	ProfessorByakuganComponent->ActivateActorXRay();
}

void AProfessorCharacter::DeactivateXRay(const FInputActionValue& InValue)
{
	ProfessorByakuganComponent->DeactivateActorXRay();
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

void AProfessorCharacter::EliminateStudent()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (!IsValid(GetPlayerState()))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = Cast<ANAPlayerState>(GetPlayerState());
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	NAPlayerState->AddProfessorScore(1);
}

void AProfessorCharacter::OnStudentAliveChanged(const ANAPlayerState* StudentPlayerState, bool bIsAlive)
{
	if (bIsAlive)
	{
		return;
	}

	if (!IsValid(GetPlayerState()))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = Cast<ANAPlayerState>(GetPlayerState());
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	NAPlayerState->AddProfessorScore(1);
}
