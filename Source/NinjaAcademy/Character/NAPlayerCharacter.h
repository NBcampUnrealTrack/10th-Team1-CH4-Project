// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GamePhase.h"
#include "Data/Struct/DisguiseStruct.h"
#include "GameFramework/Character.h"

#include "NAPlayerCharacter.generated.h"

class USkeletalMesh;
class UAnimInstance;
class USoundBase;
class USpringArmComponent;
class UCameraComponent;
class UNAPlayerNameComponent;
class USkillCooldownComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class NINJAACADEMY_API ANAPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANAPlayerCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_PlayerState() override;
	virtual void PossessedBy(AController* NewController) override;

public:
	// 이동 시 캡슐과 함께 충돌 검사할 변신 메시 (변신 안 했으면 nullptr)
	// 서버/클라 모두 같은 값이 나오도록 리플리케이트되는 값만 보고 판단
	virtual UPrimitiveComponent* GetDisguiseBodyComponent() const;

protected:
	virtual void SetActorComponentSetting();

public:
	FORCEINLINE USpringArmComponent* GetSpringArmComponent() const { return SpringArm; };
	FORCEINLINE UCameraComponent* GetCameraComponent() const { return Camera; };
	FORCEINLINE USkillCooldownComponent* GetSkillCooldownComponent() const { return SkillCooldownComponent; };

public:
	void SetReady(bool bIsReady);

	void SetPlayerSkeletalMeshVisibility(bool bIsVisible);
	void SetPlayerAnimalDisguiseData(FAnimalDisguiseData AnimalDisguiseData);
	void SetNicknameLocation(FVector NewNicknameLocation);

	void SetCharacterVisibility();
	// 로컬 플레이어 시점 기준으로 이 캐릭터의 닉네임 표시 여부를 현재 상태에서 다시 계산
	void SetNicknameVisibility();
	void SetPlayerCollision(bool InbCanCollide);

	bool IsSeparatedFromLocalViewer() const;

	// 미니게임 시작 시 달리기를 강제로 멈춰야 함. 그렇지 않으면 미니게임 종료 시 달리기 상태가 유지됨.
	void ForceStopRunning();

	// 떨어졌을때 시작지점으로 되돌아가는 함수
	void ReturnToStartPoint();

	void EnablePawn();
	void DisablePawn();

protected:
	/* Capsule Component & Skeletal Mesh Component */
	UFUNCTION()
	void OnRep_SetPlayerSkeletalMesh();

	UFUNCTION()
	void OnRep_SetSkeletalMeshVisibility();

	UFUNCTION()
	void OnRep_SetPlayerCollision();

	/* Nickname */
	UFUNCTION()
	void OnRep_SetNicknameLocation();

protected:
	/* Capsule Component & Skeletal Mesh Component */
	UFUNCTION(Server, Reliable)
	void ServerSetPlayerSkeletalMeshVisibility(bool bIsVisible);

	UFUNCTION(Server, Reliable)
	void ServerSetPlayerCollision(bool InbCanCollide);

	UFUNCTION(Server, Reliable)
	void ServerSetPlayerAnimalDisguiseData(FAnimalDisguiseData AnimalDisguiseData);

	UFUNCTION(Server, Reliable)
	void ServerSetMaxWalkSpeed(float InMaxWalkSpeed);

	/* Nickname */
	UFUNCTION(Server, Reliable)
	void ServerSetNicknameLocation(FVector NewNicknameLocation);

protected:
	void HandleRunInput(const FInputActionValue& InValue);
	void HandleStopRunningInput(const FInputActionValue& InValue);

	void HandleLookInput(const FInputActionValue& InValue);

	void HandleToggleKeyGuideInput(const FInputActionValue& InValue);

protected:
	// Esc 입력. 학생이 미니게임 중에 Esc로 미니게임을 취소할 수 있도록 virtual로 변경.
	virtual void HandleExitInput(const FInputActionValue& InValue);

	// 이동 입력. 학생의 위치 고정처럼 상황에 따라 자식 클래스가 다르게 처리할 수 있도록 virtual로 설정.
	virtual void HandleMoveInput(const FInputActionValue& InValue);

	/* Capsule Component & Skeletal Mesh Component */
	UPROPERTY(ReplicatedUsing = OnRep_SetSkeletalMeshVisibility)
	bool bIsSkeletalMeshVisible = true;

	UPROPERTY(ReplicatedUsing = OnRep_SetPlayerSkeletalMesh)
	TObjectPtr<USkeletalMesh> PlayerSkeletalMesh;

	UPROPERTY(ReplicatedUsing = OnRep_SetPlayerCollision)
	bool bCanCollide;

	UPROPERTY(Replicated)
	FVector PlayerSkeletalMeshLocation;

	UPROPERTY(Replicated)
	TObjectPtr<UClass> PlayerAnimInstance;

	UPROPERTY(Replicated)
	float PlayerCapsuleHeight;

	UPROPERTY(Replicated)
	float PlayerCapsuleRadius;

	/* Nickname */
	UPROPERTY(ReplicatedUsing = OnRep_SetNicknameLocation)
	FVector NicknameLocation;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UNAPlayerNameComponent> NAPlayerNameComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Component")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Component")
	TObjectPtr<UCameraComponent> Camera;

	// 스킬 쿨타임을 서버에서 판정하고 소유 클라이언트에 복제
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NAPlayerCharacter|Component")
	TObjectPtr<USkillCooldownComponent> SkillCooldownComponent;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Input")
	TObjectPtr<UInputAction> ToggleKeyGuideAction;

protected:
	float WalkSpeed;
	float RunSpeed;
	float NicknameOffset;

	FVector StartLocation;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> ComponentsHiddenByPreparation;

#pragma region Cosmetic

public:
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayHitEffects(const FVector& HitImpactLocation) const;

protected:
	TObjectPtr<UParticleSystem> HitParticleSystem;

	// 수리검에 맞았을 때 재생하는 사운드. 맞은 위치에서 재생되며, 거리 감쇠는 사운드(SoundCue)에 지정한 Attenuation을 따른다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Cosmetic")
	TObjectPtr<USoundBase> HitSound;

#pragma endregion
};
