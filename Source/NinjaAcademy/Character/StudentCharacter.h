// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "NinjaAcademy.h"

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
class UAnimalHiComponent;
class UNACharacterMovementComponent;
enum class EMiniGameResult : uint8;

UCLASS()
class NINJAACADEMY_API AStudentCharacter : public ANAPlayerCharacter, public IXRay
{
	GENERATED_BODY()

public:
	AStudentCharacter();

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PawnClientRestart() override;
	virtual void Tick(float DeltaTime) override;

	// Esc: 미니게임 중이면 미니게임을 취소하고, 아니면 기본 동작(Esc 메뉴 표시)을 한다.
	virtual void HandleExitInput(const FInputActionValue& InValue) override;

	// 이동: 위치 고정 중에는 이동하지 않고 A/D로 제자리에서 회전한다.
	// 회전은 이동 컴포넌트가 이동 데이터에 실어 서버와 같은 계산으로 처리한다. 여기서는 입력만 넘긴다.
	virtual void HandleMoveInput(const FInputActionValue& InValue) override;

	// 위치 고정 중에는 점프로도 위치가 바뀌지 않도록 막는다.
	virtual bool CanJumpInternal_Implementation() const override;

	// Pawn A가 Pawn B를 밟으려 할 때 B에서 아래 함수 호출 후 A에 반환, true면 발판 삼아 올라갈 수 있음
	// 물체로 변신한 동안에만 true. 동물 변신, 학생 모습은 위에 올라서면 엔진이 튕겨 낸다. (ACharacter::BaseChange → JumpOff)
	virtual bool CanBeBaseForCharacter(APawn* Pawn) const override;

	// 물체 변신 중에는 스태틱 메시만 충돌한다. (캡슐과 스켈레탈 메시는 다른 캐릭터와 충돌하지 않음) 그 외에는 부모의 모습별 충돌 설정을 따른다.
	virtual void ApplyBodyCollision() override;

	// 물체 모습: 캡슐을 메시 안쪽에 들어가는 크기로 맞춘다. (사람 크기 캡슐이 눈에 보이지 않는 채로 벽, 다른 물체와 부딪히지 않게)
	//  - 반지름: 피벗(발바닥 중심)에서 메시 옆면까지의 거리 중 가장 가까운 것. ObjectCapsuleMinRadius ~ ObjectCapsuleMaxRadius로 자른다.
	//  - 반높이: 메시 높이를 덮고, 최대 턱 높이(MaxStepHeight)까지 걸어서 오를 수 있는 크기. 엔진의 턱 오르기는 부딪힌 곳이 캡슐 중심 + (반높이 - 반지름)보다
	//    높으면 거부하므로, 2 × 반높이 - 반지름이 MaxStepHeight 이상이어야 한다.
	virtual bool GetObjectBodyCapsuleSize(float& OutRadius, float& OutHalfHeight) const override;

public:
	// 물체 변신이면 DisguiseStaticMeshComponent, 동물 변신이면 스켈레탈 메시
	virtual UPrimitiveComponent* GetDisguiseBodyComponent() const override;

public:
	// 변신 외형 설정. 서버에서만 호출한다. (클라이언트에서 호출하면 무시되며, 값은 복제로 반영된다)
	void SetPlayerObjectDisguiseData(const FObjectDisguiseData& ObjectDisguiseData);

	void ShowDisguiseFailurePart(UDisguiseDataAsset* DataAsset);
	void ClearDisguiseFailurePart();

	// 입력한 방향의 수인을 즉시 재생하고, 서버를 거쳐 다른 플레이어에게도 보여준다. (미니게임 세션 중에만)
	void PlayHandSeal(EMiniGameCommand Command);
	void StopHandSeals();
	// 재생 중인 수인의 남은 시간(초). 없으면 0.
	float GetHandSealRemainingTime() const;

	void SetPlayerAnimalComponent(UAnimMontage* CryMontage, UAnimMontage* HiMontage, USoundBase* CrySound);

	// 변신할 자리/회전으로 옮긴다. 서버에서만 호출한다.
	// 조종하는 클라이언트도 이동 보정을 기다리지 않고 바로 같은 자리로 옮긴다. (ClientMoveToDisguiseLocation)
	void MoveToDisguiseLocation(const FVector& NewLocation, const FRotator& NewRotation);

	// 수리검에 맞았을 때 서버에서 호출한다. 이미 탈락한 학생이면 아무것도 하지 않는다.
	void OnHitByShuriken();

	// 이미 탈락 처리된 학생인지 여부
	// 탈락하면 관전으로 전환되며 possess가 풀려 PlayerState가 사라지므로, PlayerState가 없거나 생존 상태가 아니면 탈락한 것으로 본다.
	bool IsEliminated() const;

	// 변신 성공 시 서버가 호출. 모든 머신에서 연기 이펙트 재생
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayDisguiseEffect() const;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastDisableStudent();

	// 테스트용. 수리검에 맞았을 때 기절 상태를 클라이언트에서 확인하기 위해 사용.
	UFUNCTION(Client, Reliable)
	void ClientGetFaint();
	void RecoverFromFaint();

	virtual void ActivateXRay() override;
	virtual void DeactivateXRay() override;

	FORCEINLINE UStaticMeshComponent* GetDisguiseStaticMeshComponent() const { return DisguiseStaticMeshComponent; };
	FORCEINLINE UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; };
	FORCEINLINE UDisguiseComponent* GetDisguiseComponent() const { return DisguiseComponent; };
	FORCEINLINE UStudentMinigameComponent* GetStudentMinigameComponent() const { return StudentMinigameComponent; };
	FORCEINLINE UAnimalCryingComponent* GetAnimalCryingComponent() const { return AnimalCryingComponent; };
	FORCEINLINE UAnimalHiComponent* GetAnimalHiComponent() const { return AnimalHiComponent; };

	// 회전 고정·위치 고정을 모두 해제한다.
	// 버튼을 뗐다는 입력 이벤트를 받지 못할 수 있는 상황(Esc 메뉴 열기, 재빙의)에서 호출한다.
	void ClearMovementLock();

protected:
	UFUNCTION()
	void OnRep_SetDisguiseStaticMesh();

protected:
	// 서버가 옮긴 변신 자리로 조종하는 클라이언트도 바로 옮긴다. (안 그러면 옛 위치에서 변신했다가 이동 보정으로 끌려감)
	UFUNCTION(Client, Reliable)
	void ClientMoveToDisguiseLocation(FVector NewLocation, FRotator NewRotation);

	UFUNCTION(Server, Reliable)
	void ServerPlayHandSeal(EMiniGameCommand Command);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayHandSeal(EMiniGameCommand Command);
	UFUNCTION(Server, Reliable)
	void ServerStopHandSeals();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastStopHandSeals();

	bool CanPlayHandSeal() const;
	void PlayHandSealLocal(EMiniGameCommand Command);
	void StopHandSealsLocal();

	// 이동 고정 모드를 서버에 알린다. (위치 고정 회전은 이동 데이터로 전달되므로, 서버는 이 값으로 회전 고정 설정을 맞춘다)
	UFUNCTION(Server, Reliable)
	void ServerSetMovementLockMode(EMovementLockMode NewMode);

protected:
	void HandleDisguiseInput(const FInputActionValue& InValue);

	void HandleViewInfoInput(const FInputActionValue& InValue);
	void HandleStopViewingInfoInput(const FInputActionValue& InValue);

	void HandleCryInput(const FInputActionValue& InValue);
	void HandleHiInput(const FInputActionValue& InValue);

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
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|HandSeals")
	TMap<EMiniGameCommand, TObjectPtr<UAnimMontage>> HandSealMontages;

	UPROPERTY(ReplicatedUsing = OnRep_SetDisguiseStaticMesh)
	TObjectPtr<UStaticMesh> DisguiseStaticMesh;

	// 물체로 변신했을 때 캡슐 반지름의 범위(cm). (GetObjectBodyCapsuleSize)
	// 반지름이 크면 둥근 아랫부분이 낮은 물체의 윗면 가장자리에 걸려서, 올라서려다 떨어지기를 반복하며 떨린다. 최대는 올라설 물체의 높이(MaxStepHeight 근처)보다 작게 둔다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|ObjectCapsule", meta = (ClampMin = "1"))
	float ObjectCapsuleMinRadius = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|ObjectCapsule", meta = (ClampMin = "1"))
	float ObjectCapsuleMaxRadius = 30.f;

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
	TObjectPtr<UAnimalHiComponent> AnimalHiComponent;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> DisguiseAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> ViewInfoAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Animal")
	TObjectPtr<UInputAction> CryAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Animal")
	TObjectPtr<UInputAction> HiAction;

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

private:
	UFUNCTION()
	void OnRep_DisguiseFailurePart();

	UPROPERTY(ReplicatedUsing = OnRep_DisguiseFailurePart)
	FDisguiseFailurePartState DisguiseFailurePartState;

	UPROPERTY(VisibleDefaultsOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UStaticMeshComponent> DisguiseFailurePartComponent;

	FTimerHandle DisguiseFailurePartTimer;

	TWeakObjectPtr<UAnimInstance> HandSealAnimInstance;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveHandSealMontage;
	bool bHandSealsDisabled = false;

	// 현재 적용 중인 이동 고정 모드. 한 번에 하나만 적용된다.
	EMovementLockMode MovementLockMode = EMovementLockMode::None;

	// 각 버튼이 눌려 있는지 여부. 어떤 모드를 켤지는 Tick에서 한 번에 정한다.
	bool bRotationLockHeld = false;
	bool bPositionLockHeld = false;

	// 이동 고정을 해제할 때 되돌릴 bOrientRotationToMovement 기본값
	bool bDefaultOrientRotationToMovement = true;
};
