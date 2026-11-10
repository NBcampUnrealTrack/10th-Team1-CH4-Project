// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/NAPlayerCharacter.h"

#include "ProfessorCharacter.generated.h"

class UProfessorAttackComponent;
class UProfessorByakuganComponent;

UCLASS()
class NINJAACADEMY_API AProfessorCharacter : public ANAPlayerCharacter
{
	GENERATED_BODY()

public:
	AProfessorCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	UFUNCTION()
	void OnStudentAliveChanged(const ANAPlayerState* StudentPlayerState, bool bIsAlive);

	void EliminateStudent();

private:
	void HandleAttackInput(const FInputActionValue& InValue);
	void HandleXRaySightInput(const FInputActionValue& InValue);

	void HandleViewInfoInput(const FInputActionValue& InValue);
	void HandleStopViewingInfoInput(const FInputActionValue& InValue);

	// 임시 하이라이트 On/Off 테스트용
	void ActivateXRay(const FInputActionValue& InValue);
	void DeactivateXRay(const FInputActionValue& InValue);

	void ResetAttackCooldown();
	void ResetXRaySightCooldown();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Input")
	TObjectPtr<UInputAction> XRaySightAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Input")
	TObjectPtr<UInputAction> ViewInfoAction;

	// 임시 하이라이트 On/Off 테스트용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Input")
	TObjectPtr<UInputAction> ActivateHighlightInput;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Input")
	TObjectPtr<UInputAction> DeactivateHighlightInput;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Value")
	float AttackCooldown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Value")
	float XRaySightCooldown;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ProfessorCharacter|Components")
	TObjectPtr<UProfessorAttackComponent> ProfessorAttackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ProfessorCharacter|Components")
	TObjectPtr<UProfessorByakuganComponent> ProfessorByakuganComponent;

private:
	bool bCanAttack;
	bool bCanXRaySight;

	FTimerHandle AttackTimer;
	FTimerHandle XRaySightTimer;
};
