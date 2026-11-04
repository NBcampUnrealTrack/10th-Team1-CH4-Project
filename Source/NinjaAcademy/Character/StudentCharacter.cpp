// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "NinjaAcademy.h"

#include "Character/StudentMinigameComponent.h"
#include "Component/DisguiseComponent.h"
#include "Component/InteractionComponent.h"
#include "Components/StaticMeshComponent.h"

AStudentCharacter::AStudentCharacter()
{
	DisguiseStaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disguise Static Mesh"));
	DisguiseStaticMeshComponent->SetupAttachment(GetRootComponent());

	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));
	DisguiseComponent = CreateDefaultSubobject<UDisguiseComponent>(TEXT("Disguise Component"));
	StudentMinigameComponent = CreateDefaultSubobject<UStudentMinigameComponent>(TEXT("Student Minigame Component"));
}

void AStudentCharacter::BeginPlay()
{
	Super::BeginPlay();

	DisguiseStaticMeshComponent->SetStaticMesh(nullptr);

	SetActorComponentSetting();
}

void AStudentCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(DisguiseAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleDisguiseInput);
		EnhancedInput->BindAction(MiniGameUpAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameUpInput);
		EnhancedInput->BindAction(MiniGameDownAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameDownInput);
		EnhancedInput->BindAction(MiniGameLeftAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameLeftInput);
		EnhancedInput->BindAction(MiniGameRightAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameRightInput);
	}
}

void AStudentCharacter::SetActorComponentSetting()
{
	if (IsValid(DisguiseComponent))
	{
		DisguiseComponent->SetOwner(this);
	}

	if (IsValid(StudentMinigameComponent))
	{
		StudentMinigameComponent->SetOwner(this);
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

void AStudentCharacter::Disguise()
{
	if (!IsValid(Controller) || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->Disguise();
}

void AStudentCharacter::SetDisguiseStaticMesh(UStaticMesh* StaticMesh)
{
	if (!IsValid(DisguiseStaticMeshComponent))
	{
		return;
	}

	DisguiseStaticMeshComponent->SetStaticMesh(StaticMesh);
}

void AStudentCharacter::HandleDisguiseInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller) || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->HandleDisguiseInput();
}

void AStudentCharacter::HandleMiniGameUpInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowUp);
}

void AStudentCharacter::HandleMiniGameDownInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowDown);
}

void AStudentCharacter::HandleMiniGameLeftInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowLeft);
}

void AStudentCharacter::HandleMiniGameRightInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowRight);
}
