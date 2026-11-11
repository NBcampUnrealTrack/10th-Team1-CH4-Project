// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Struct/DisguiseStruct.h"
#include "GameFramework/Character.h"

#include "NAPlayerCharacter.generated.h"

class USkeletalMesh;
class UAnimInstance;
class USpringArmComponent;
class UCameraComponent;
class UNAPlayerNameComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class NINJAACADEMY_API ANAPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANAPlayerCharacter();

protected:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void SetActorComponentSetting();

public:
	FORCEINLINE USpringArmComponent* GetSpringArmComponent() const { return SpringArm; };
	FORCEINLINE UCameraComponent* GetCameraComponent() const { return Camera; };

public:
	void SetPlayerSkeletalMeshVisibility(bool bIsVisible);
	void SetPlayerAnimalDisguiseData(FAnimalDisguiseData AnimalDisguiseData);

	// 미니게임 시작 시 달리기를 강제로 멈춰야 함. 그렇지 않으면 미니게임 종료 시 달리기 상태가 유지됨.
	void ForceStopRunning();

	// 떨어졌을때 시작지점으로 되돌아가는 함수
	void ReturnToStartPoint();

private:
	UFUNCTION()
	void OnRep_SetPlayerSkeletalMesh();

	UFUNCTION()
	void OnRep_SetSkeletalMeshVisibility();

private:
	UFUNCTION(Server, Reliable)
	void ServerSetPlayerSkeletalMeshVisibility(bool bIsVisible);

	UFUNCTION(Server, Reliable)
	void ServerSetPlayerAnimalDisguiseData(FAnimalDisguiseData AnimalDisguiseData);

	UFUNCTION(Server, Reliable)
	void ServerSetMaxWalkSpeed(float InMaxWalkSpeed);

private:
	void HandleMoveInput(const FInputActionValue& InValue);
	void HandleRunInput(const FInputActionValue& InValue);
	void HandleStopRunningInput(const FInputActionValue& InValue);

	void HandleLookInput(const FInputActionValue& InValue);

	void HandleExitInput(const FInputActionValue& InValue);

protected:
	UPROPERTY(ReplicatedUsing = OnRep_SetSkeletalMeshVisibility)
	bool bIsSkeletalMeshVisible = true;

	UPROPERTY(ReplicatedUsing = OnRep_SetPlayerSkeletalMesh)
	TObjectPtr<USkeletalMesh> PlayerSkeletalMesh;

	UPROPERTY(Replicated)
	FVector PlayerSkeletalMeshLocation;

	UPROPERTY(Replicated)
	TObjectPtr<UClass> PlayerAnimInstance;

	UPROPERTY(Replicated)
	float PlayerCapsuleHeight;

	UPROPERTY(Replicated)
	float PlayerCapsuleRadius;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UNAPlayerNameComponent> NAPlayerNameComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Components")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Components")
	TObjectPtr<UCameraComponent> Camera;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> RunAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> ExitAction;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Movement")
	float WalkSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Movement")
	float RunSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Offset")
	float NicknameOffset;

	FVector StartLocation;
#pragma region Cosmetic

public:
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayHitEffects(const FVector& HitImpactLocation) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPlayerCharacter|Cosmetic")
	TObjectPtr<UParticleSystem> HitParticleSystem;

#pragma endregion
};
