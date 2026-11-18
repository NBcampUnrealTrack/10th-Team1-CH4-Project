// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/SpectatorPawn.h"

#include "NASpectatorPawn.generated.h"

class UInputAction;
struct FInputActionValue;

/**
 *
 */
UCLASS()
class NINJAACADEMY_API ANASpectatorPawn : public ASpectatorPawn
{
	GENERATED_BODY()

public:
	ANASpectatorPawn();
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ExitAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ToggleKeyGuideAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PrevViewTargetAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> NextViewTargetAction;

private:
	void HandleExitInput(const FInputActionValue& InValue);
	void HandleToggleKeyGuideInput(const FInputActionValue& InValue);
	void HandlePrevViewTargetInput(const FInputActionValue& InValue);
	void HandleNextViewTargetInput(const FInputActionValue& InValue);
};
