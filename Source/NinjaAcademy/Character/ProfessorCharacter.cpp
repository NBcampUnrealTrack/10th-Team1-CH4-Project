// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Character/ProfessorAttackComponent.h"
#include "Character/ProfessorByakuganComponent.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/SkillType.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "Manager/PlayerEventManager.h"

AProfessorCharacter::AProfessorCharacter()
	: bCanAttack(true)
	, bCanXRaySight(true)
{
	if (IsValid(GetWorld()))
	{
		GetWorld()->GetTimerManager().ClearTimer(AttackTimer);
		GetWorld()->GetTimerManager().ClearTimer(XRaySightTimer);
	}

	ProfessorAttackComponent = CreateDefaultSubobject<UProfessorAttackComponent>(TEXT("ProfessorAttackComponent"));
	ProfessorByakuganComponent = CreateDefaultSubobject<UProfessorByakuganComponent>(TEXT("ProfessorByakuganComponent"));

	bUseControllerRotationYaw = true; // 교수는 항상 카메라 방향으로 몸을 돌려야 함.
}

void AProfessorCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			AttackCooldown = GameSettingManager->GetProfessorAttackCooldown();
			XRaySightCooldown = GameSettingManager->GetProfessorSkillCooldown();
		}
	}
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

	// 스킬 슬롯 위젯에 쿨타임 시작 알림
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(this))
	{
		PlayerEventManager->NotifySkillCooldownStarted(ESkillType::Attack, AttackCooldown);
	}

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

	// 스킬 슬롯 위젯에 쿨타임 시작 알림
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(this))
	{
		PlayerEventManager->NotifySkillCooldownStarted(ESkillType::XRay, XRaySightCooldown);
	}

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

	// 스킬 슬롯 위젯에 쿨타임 초기화 알림
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(this))
	{
		PlayerEventManager->NotifySkillCooldownReset(ESkillType::Attack);
	}
}

void AProfessorCharacter::ResetXRaySightCooldown()
{
	GetWorld()->GetTimerManager().ClearTimer(XRaySightTimer);

	bCanXRaySight = true;

	// 스킬 슬롯 위젯에 쿨타임 초기화 알림
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(this))
	{
		PlayerEventManager->NotifySkillCooldownReset(ESkillType::XRay);
	}
}

void AProfessorCharacter::EliminateStudent()
{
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
