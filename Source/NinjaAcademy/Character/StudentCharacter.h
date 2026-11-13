// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/NAPlayerCharacter.h"
#include "Character/XRay.h"
#include "Data/Enum/MovementLockMode.h"
#include "Data/Struct/DisguiseStruct.h"

#include "StudentCharacter.generated.h"

class ANAPlayerState;
class UStaticMeshComponent;
class UInteractionComponent;
class UDisguiseComponent;
class UStudentMinigameComponent;
class UAnimalCryingComponent;
class UAnimalEatingComponent;
enum class EMiniGameResult : uint8;

UCLASS()
class NINJAACADEMY_API AStudentCharacter : public ANAPlayerCharacter, public IXRay
{
	GENERATED_BODY()

public:
	AStudentCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PawnClientRestart() override;
	virtual void Tick(float DeltaTime) override;

	// Esc: 미니게임 중이면 미니게임을 취소하고, 아니면 기본 동작(Esc 메뉴 표시)을 한다.
	virtual void HandleExitInput(const FInputActionValue& InValue) override;

	// 이동: 위치 고정 중에는 이동하지 않고 A/D로 제자리에서 회전한다.
	virtual void HandleMoveInput(const FInputActionValue& InValue) override;

	// 위치 고정 중에는 점프로도 위치가 바뀌지 않도록 막는다.
	virtual bool CanJumpInternal_Implementation() const override;

	// Pawn A가 Pawn B를 밟으려 할 때 B에서 아래 함수 호출 후 A에 반환, true면 발판 삼아 올라갈 수 있음
	virtual bool CanBeBaseForCharacter(APawn* Pawn) const override;

public:
	// 물체 변신이면 DisguiseStaticMeshComponent, 동물 변신이면 스켈레탈 메시
	virtual UPrimitiveComponent* GetDisguiseBodyComponent() const override;

public:
	// 미니게임 결과가 Partial 또는 Success일 때 호출된다. 결과는 변신 점수 계산에 쓰인다.
	void Disguise(EMiniGameResult MiniGameResult);

	void SetPlayerObjectDisguiseData(FObjectDisguiseData ObjectDisguiseData);
	void SetPlayerAnimalComponent(UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound);
	void OnHitByShuriken();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastDisableStudent();

	// 테스트용. 수리검에 맞았을 때 기절 상태를 클라이언트에서 확인하기 위해 사용.
	UFUNCTION(Client, Reliable)
	void ClientGetFaint();
	void RecoverFromFaint();

	virtual void ActivateXRay() override;
	virtual void DeactivateXRay() override;

	FORCEINLINE UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; };
	FORCEINLINE UDisguiseComponent* GetDisguiseComponent() const { return DisguiseComponent; };
	FORCEINLINE UStudentMinigameComponent* GetStudentMinigameComponent() const { return StudentMinigameComponent; };
	FORCEINLINE UAnimalCryingComponent* GetAnimalCryingComponent() const { return AnimalCryingComponent; };
	FORCEINLINE UAnimalEatingComponent* GetAnimalEatingComponent() const { return AnimalEatingComponent; };

	// 회전 고정·위치 고정을 모두 해제한다.
	// 버튼을 뗐다는 입력 이벤트를 받지 못할 수 있는 상황(Esc 메뉴 열기, 재빙의)에서 호출한다.
	void ClearMovementLock();

private:
	UFUNCTION()
	void OnRep_SetDisguiseStaticMesh();

private:
	UFUNCTION(Server, Reliable)
	void ServerSetPlayerObjectDisguiseData(FObjectDisguiseData ObjectDisguiseData);
	UFUNCTION(Server, Reliable)
	void ServerSetPlayerAnimalComponent(UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound);

	// 이동 고정 모드를 서버에 알린다. ActorYaw는 오너 클라이언트가 마지막으로 돌린 방향이다.
	UFUNCTION(Server, Reliable)
	void ServerSetMovementLockMode(EMovementLockMode NewMode, float ActorYaw);

	// 위치 고정 중 오너 클라이언트가 돌린 방향을 서버에 알린다. 서버가 이를 다른 플레이어에게 복제한다.
	UFUNCTION(Server, Unreliable)
	void ServerSetLockedYaw(float NewYaw);

private:
	void HandleDisguiseInput(const FInputActionValue& InValue);

	void HandleViewInfoInput(const FInputActionValue& InValue);
	void HandleStopViewingInfoInput(const FInputActionValue& InValue);

	void HandleCryInput(const FInputActionValue& InValue);
	void HandleEatInput(const FInputActionValue& InValue);

	void HandleMiniGameUpInput(const FInputActionValue& InValue);
	void HandleMiniGameDownInput(const FInputActionValue& InValue);
	void HandleMiniGameLeftInput(const FInputActionValue& InValue);
	void HandleMiniGameRightInput(const FInputActionValue& InValue);

	void HandleRotationLockStarted(const FInputActionValue& InValue);
	void HandleRotationLockEnded(const FInputActionValue& InValue);
	void HandlePositionLockStarted(const FInputActionValue& InValue);
	void HandlePositionLockEnded(const FInputActionValue& InValue);

	// 눌려 있는 버튼으로 이번 프레임의 이동 고정 모드를 정한다.
	// 먼저 누른 쪽이 우선이고, 같은 프레임에 동시에 눌렀다면 회전 고정이 우선이다.
	EMovementLockMode ResolveMovementLockMode() const;

	// 이 클라이언트에 모드를 적용하고, 서버가 아니면 서버에도 알린다.
	void SetMovementLockMode(EMovementLockMode NewMode);

	// 모드에 따라 이동 컴포넌트 설정을 바꾼다. 오너 클라이언트와 서버에서 각각 실행된다.
	void ApplyMovementLockMode(EMovementLockMode NewMode);

protected:
	UPROPERTY(ReplicatedUsing = OnRep_SetDisguiseStaticMesh)
	TObjectPtr<UStaticMesh> DisguiseStaticMesh;

	UPROPERTY(Replicated)
	FVector DisguiseStaticMeshLocation;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UStaticMeshComponent> DisguiseStaticMeshComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UDisguiseComponent> DisguiseComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UStudentMinigameComponent> StudentMinigameComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UAnimalCryingComponent> AnimalCryingComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UAnimalEatingComponent> AnimalEatingComponent;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> DisguiseAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> ViewInfoAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Animal")
	TObjectPtr<UInputAction> CryAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Animal")
	TObjectPtr<UInputAction> EatAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameUpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameDownAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameLeftAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameRightAction;

	// 누르는 동안 회전 고정 (좌클릭)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|MovementLock")
	TObjectPtr<UInputAction> RotationLockAction;

	// 누르는 동안 위치 고정 (우클릭)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|MovementLock")
	TObjectPtr<UInputAction> PositionLockAction;

protected:
	// 위치 고정 중 A/D로 회전하는 속도 (초당 도)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|MovementLock", meta = (ClampMin = "0.0"))
	float PositionLockTurnRate = 120.f;

private:
	// 현재 적용 중인 이동 고정 모드. 한 번에 하나만 적용된다.
	EMovementLockMode MovementLockMode = EMovementLockMode::None;

	// 각 버튼이 눌려 있는지 여부. 어떤 모드를 켤지는 Tick에서 한 번에 정한다.
	bool bRotationLockHeld = false;
	bool bPositionLockHeld = false;

	// 이동 고정을 해제할 때 되돌릴 bOrientRotationToMovement 기본값
	bool bDefaultOrientRotationToMovement = true;

	// 위치 고정 중 회전 방향을 서버에 마지막으로 보낸 월드 시간(초)
	double LastLockedYawSyncTime = 0.0;
};
