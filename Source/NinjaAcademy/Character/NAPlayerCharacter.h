// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/Character.h"

#include "NAPlayerCharacter.generated.h"

class USkeletalMesh;
class USpringArmComponent;
class UCameraComponent;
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

public:
	FORCEINLINE USpringArmComponent* GetSpringArmComponent() const { return SpringArm; };
	FORCEINLINE UCameraComponent* GetCameraComponent() const { return Camera; };

public:
	void SetPlayerSkeletalMesh(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius);

	// 미니게임 시작 시 달리기를 강제로 멈춰야 함. 그렇지 않으면 미니게임 종료 시 달리기 상태가 유지됨.
	void ForceStopRunning();

private:
	UFUNCTION()
	void OnRep_SetPlayerSkeletalMesh();

	UFUNCTION(Server, Reliable)
	void ServerSetPlayerSkeletalMesh(USkeletalMesh* SkeletalMesh, float CollisionHeight, float CollisionRadius);

	UFUNCTION(Server, Reliable)
	void SetMaxWalkSpeed(float InMaxWalkSpeed);

	void HandleMoveInput(const FInputActionValue& InValue);
	void HandleRunInput(const FInputActionValue& InValue);
	void HandleStopRunningInput(const FInputActionValue& InValue);
	void HandleLookInput(const FInputActionValue& InValue);

protected:
	UPROPERTY(ReplicatedUsing = OnRep_SetPlayerSkeletalMesh)
	TObjectPtr<USkeletalMesh> PlayerSkeletalMesh;

	UPROPERTY(Replicated)
	float PlayerCapsuleHeight;

	UPROPERTY(Replicated)
	float PlayerCapsuleRadius;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> RunAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> JumpAction;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Components")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Components")
	TObjectPtr<UCameraComponent> Camera;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Movement")
	float WalkSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Movement")
	float RunSpeed;
};
