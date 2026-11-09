// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/PlayerController.h"

#include "NAPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class AStudentCharacter;
class ANAPlayerCharacter;

UCLASS()
class NINJAACADEMY_API ANAPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANAPlayerController();
	virtual void PawnPendingDestroy(APawn* InPawn) override;

protected:
	virtual void BeginPlay() override;

	virtual void OnPossess(APawn* InPawn) override;

public:
	void SetInputMappingContext();
	void AddAnimalMappingContext();
	void RemoveAnimalMappingContext();

	void ChangeStateToSpectator();
	void SetSpectateTarget(APlayerState* Target);
	virtual void SetViewTarget(class AActor* NewViewTarget, FViewTargetTransitionParams TransitionParams = FViewTargetTransitionParams()) override;

	FORCEINLINE ANAPlayerCharacter* GetPossessingCharacter() const { return NAPlayerCharacter; }

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> MoveMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> LookMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Student")
	TObjectPtr<UInputMappingContext> StudentInteractionMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Student")
	TObjectPtr<UInputMappingContext> StudentMiniGameMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Professor")
	TObjectPtr<UInputMappingContext> ProfessorMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Animal")
	TObjectPtr<UInputMappingContext> AnimalMappingContext;

private:
	UPROPERTY()
	TObjectPtr<ANAPlayerCharacter> NAPlayerCharacter;
};
