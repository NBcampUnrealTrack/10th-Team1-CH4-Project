// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorCharacter.h"

#include "Animation/AnimMontage.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Character/ProfessorAttackComponent.h"
#include "Character/ProfessorByakuganComponent.h"
#include "Component/SkillCooldownComponent.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/SkillType.h"

AProfessorCharacter::AProfessorCharacter()
{
	ProfessorAttackComponent = CreateDefaultSubobject<UProfessorAttackComponent>(TEXT("ProfessorAttackComponent"));
	ProfessorByakuganComponent = CreateDefaultSubobject<UProfessorByakuganComponent>(TEXT("ProfessorByakuganComponent"));

	bUseControllerRotationYaw = true; // 교수는 항상 카메라 방향으로 몸을 돌려야 함.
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
	if (!IsLocallyControlled() || !IsValid(ProfessorAttackComponent) || !IsValid(SkillCooldownComponent))
	{
		return;
	}

	// 공격할 수 없는 단계이거나 쿨타임 중이면 서버에 요청하지 않는다. (최종 판정은 서버가 한다)
	if (ProfessorAttackComponent->CanAttack() == false)
	{
		return;
	}

	// 쿨타임 UI와 몽타주는 서버 응답을 기다리지 않고 먼저 시작한다.
	// 서버가 공격을 거부하면 쿨타임 UI는 서버 상태로 되돌아간다. (리슨 서버 호스트는 예측 없이 서버 판정이 바로 반영됨)
	SkillCooldownComponent->PredictCooldown(ESkillType::Attack, ProfessorAttackComponent->GetAttackCooldown());
	PlayAttackMontage();

	// 서버에 공격 요청 (리슨 서버 호스트 포함)
	ProfessorAttackComponent->Fire();
}

void AProfessorCharacter::MulticastPlayAttackMontage_Implementation()
{
	// 공격한 본인은 입력 시점에 이미 재생했으므로 다시 재생하지 않는다
	if (IsLocallyControlled())
	{
		return;
	}

	PlayAttackMontage();
}

void AProfessorCharacter::PlayAttackMontage()
{
	if (GetNetMode() != NM_DedicatedServer && IsValid(AttackMontage))
	{
		PlayAnimMontage(AttackMontage);
	}
}

void AProfessorCharacter::HandleXRaySightInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(ProfessorByakuganComponent))
	{
		return;
	}

	// 쓸 수 없는 단계, 쿨타임 중, 서버 응답 대기 중이면 요청하지 않는다. (최종 판정은 서버가 한다)
	if (ProfessorByakuganComponent->CanUseByakugan() == false)
	{
		return;
	}

	// 서버가 승인한 뒤에 연출과 하이라이트를 실행한다. 쿨타임 UI는 서버 쿨타임이 복제되면 시작된다.
	ProfessorByakuganComponent->RequestByakugan();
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

void AProfessorCharacter::EliminateStudent()
{
	if (HasAuthority() == false || !IsValid(GetPlayerState()))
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
