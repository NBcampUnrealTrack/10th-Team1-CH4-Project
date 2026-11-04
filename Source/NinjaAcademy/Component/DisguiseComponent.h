// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "AI/NAAnimalBase.h"
#include "Components/ActorComponent.h"

#include "DisguiseComponent.generated.h"

class UDisguiseManager;
class ANAPlayerController;
class AStudentCharacter;
class UInteractionComponent;
class UStudentMinigameComponent;
class USkeletalMesh;
class UAnimInstance;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent), Blueprintable)
class NINJAACADEMY_API UDisguiseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDisguiseComponent();

protected:
	virtual void BeginPlay() override;

public:
	void HandleDisguiseInput();
	void TryToDisguiseInLobby();
	void TryToDisguiseInPlay();
	void Disguise();
	void Undisguise();

	void SetOwner(AStudentCharacter* Owner);
	void SetSetting();

	FORCEINLINE USkeletalMesh* GetDefaultSkeletalMesh() const { return DefaultSkeletalMesh; };
	FORCEINLINE TSubclassOf<UAnimInstance> GetDefaultAnimClass() const { return DefaultAnimClass; };

private:
	void ResetDisguiseCooldown();

protected:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AStudentCharacter> OwnerCharacter;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ANAPlayerController> OwnerController;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UInteractionComponent> InteractionComponent;
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UStudentMinigameComponent> StudentMinigameComponent;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UDisguiseManager> DisguiseManager;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|Value")
	float DisguiseCooldown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|Data")
	TObjectPtr<USkeletalMesh> ReadyDisguiseSkeletalMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|Data")
	TSubclassOf<UAnimInstance> ReadyDisguiseAnimClass;

private:
	TObjectPtr<USkeletalMesh> DefaultSkeletalMesh;
	TSubclassOf<UAnimInstance> DefaultAnimClass;

	AActor* TargetActor;

	bool bCanDisguise;

	FTimerHandle DisguiseTimer;
};
