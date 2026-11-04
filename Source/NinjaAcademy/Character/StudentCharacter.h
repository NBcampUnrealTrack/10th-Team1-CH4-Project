// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/NAPlayerCharacter.h"

#include "StudentCharacter.generated.h"

class ANAPlayerState;
class UStaticMeshComponent;
class UInteractionComponent;
class UDisguiseComponent;
class UStudentMinigameComponent;

UCLASS()
class NINJAACADEMY_API AStudentCharacter : public ANAPlayerCharacter
{
	GENERATED_BODY()

public:
	AStudentCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	void SetActorComponentSetting();

	void EnablePawn();
	void DisablePawn();
	void Disguise();

	void SetDisguiseStaticMesh(UStaticMesh* StaticMesh);

	FORCEINLINE UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; };
	FORCEINLINE UDisguiseComponent* GetDisguiseComponent() const { return DisguiseComponent; };
	FORCEINLINE UStudentMinigameComponent* GetStudentMinigameComponent() const { return StudentMinigameComponent; };

private:
	void HandleDisguiseInput(const FInputActionValue& InValue);
	void HandleMiniGameUpInput(const FInputActionValue& InValue);
	void HandleMiniGameDownInput(const FInputActionValue& InValue);
	void HandleMiniGameLeftInput(const FInputActionValue& InValue);
	void HandleMiniGameRightInput(const FInputActionValue& InValue);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Mesh")
	TObjectPtr<UStaticMeshComponent> DisguiseStaticMeshComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UDisguiseComponent> DisguiseComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UStudentMinigameComponent> StudentMinigameComponent;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> DisguiseAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> MiniGameUpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> MiniGameDownAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> MiniGameLeftAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> MiniGameRightAction;
};
