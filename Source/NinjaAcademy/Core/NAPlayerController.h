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

protected:
	virtual void BeginPlay() override;
	virtual void ReceivedPlayer() override;
	virtual void OnRep_PlayerState() override;

	virtual void OnPossess(APawn* InPawn) override;

public:
	void SetInputMappingContext();
	void AddAnimalMappingContext();
	void RemoveAnimalMappingContext();

	FORCEINLINE ANAPlayerCharacter* GetPossessingCharacter() const { return NAPlayerCharacter; }

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> MoveMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> LookMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> AdditionalMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Student")
	TObjectPtr<UInputMappingContext> StudentInteractionMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Student")
	TObjectPtr<UInputMappingContext> StudentMiniGameMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Professor")
	TObjectPtr<UInputMappingContext> ProfessorMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Animal")
	TObjectPtr<UInputMappingContext> AnimalMappingContext;

private:
	void InitializeNickname();

	UPROPERTY()
	TObjectPtr<ANAPlayerCharacter> NAPlayerCharacter;
};
