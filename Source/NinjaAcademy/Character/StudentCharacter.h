// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/NAPlayerCharacter.h"

#include "StudentCharacter.generated.h"

class UInteractionComponent;

UCLASS()
class NINJAACADEMY_API AStudentCharacter : public ANAPlayerCharacter
{
	GENERATED_BODY()

public:
	AStudentCharacter();

protected:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	void EnablePawn();
	void DisablePawn();

	FORCEINLINE UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; };

private:
	void HandleDisguiseInput(const FInputActionValue& InValue);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Components")
	TObjectPtr<UInteractionComponent> InteractionComponent;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> DisguiseAction;
};
