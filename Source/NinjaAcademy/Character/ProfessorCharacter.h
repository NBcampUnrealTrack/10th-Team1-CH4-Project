// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/NAPlayerCharacter.h"

#include "ProfessorCharacter.generated.h"

class UProfessorAttackComponent;

UCLASS()
class NINJAACADEMY_API AProfessorCharacter : public ANAPlayerCharacter
{
	GENERATED_BODY()

public:
	AProfessorCharacter();

protected:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	void HandleAttackInput(const FInputActionValue& InValue);
	void HandleXRaySightInput(const FInputActionValue& InValue);

	void ResetAttackCooldown();
	void ResetXRaySightCooldown();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Input")
	TObjectPtr<UInputAction> XRaySightAction;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Value")
	float AttackCooldown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ProfessorCharacter|Value")
	float XRaySightCooldown;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ProfessorCharacter|Components")
	TObjectPtr<UProfessorAttackComponent> ProfessorAttackComponent;

private:
	bool bCanAttack;
	bool bCanXRaySight;

	FTimerHandle AttackTimer;
	FTimerHandle XRaySightTimer;
};
