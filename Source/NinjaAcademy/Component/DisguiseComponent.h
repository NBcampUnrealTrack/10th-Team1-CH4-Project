// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "AI/NAAnimalBase.h"
#include "Components/ActorComponent.h"
#include "Data/Enum/PlayerFormType.h"

#include "DisguiseComponent.generated.h"

class UDisguiseManager;
class ANAPlayerController;
class AStudentCharacter;
class UInteractionComponent;
class UStudentMinigameComponent;
class USkeletalMesh;
class UAnimInstance;
class UDisguiseDataAsset;
enum class EMiniGameResult : uint8;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnPlayerFormChanged, EPlayerFormType);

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
	void Disguise(EMiniGameResult MiniGameResult); // 미니게임 결과(Partial/Success)에 따라 변신 점수가 달라진다.
	void Undisguise();

	void SetOwner(AStudentCharacter* Owner);
	void SetSetting();

	EPlayerFormType GetPlayerForm() const { return PlayerForm; }
	void SetPlayerForm(EPlayerFormType NewForm);
	FOnPlayerFormChanged OnPlayerFormChanged;

	FORCEINLINE UDataTable* GetDisguiseDataTable() const { return DisguiseDataTable; };
	FORCEINLINE USkeletalMesh* GetDefaultSkeletalMesh() const { return DefaultSkeletalMesh; };
	FORCEINLINE TSubclassOf<UAnimInstance> GetDefaultAnimClass() const { return DefaultAnimClass; };
	FORCEINLINE float GetDefaultCapsuleHeight() const { return DefaultCapsuleHeight; };
	FORCEINLINE float GetDefaultCapsuleRadius() const { return DefaultCapsuleRadius; };
	FORCEINLINE AActor* GetTargetActor() const { return TargetActor; };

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|DataAsset")
	TObjectPtr<UDisguiseDataAsset> ReadyDisguiseDataAsset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|DataTable")
	UDataTable* DisguiseDataTable;

private:
	TObjectPtr<USkeletalMesh> DefaultSkeletalMesh;
	TSubclassOf<UAnimInstance> DefaultAnimClass;
	float DefaultCapsuleHeight;
	float DefaultCapsuleRadius;

	AActor* TargetActor;

	bool bCanDisguise;
	EPlayerFormType PlayerForm = EPlayerFormType::Student;

	FTimerHandle DisguiseTimer;
};
