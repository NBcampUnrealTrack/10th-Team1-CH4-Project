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

	// 조종하는 컨트롤러가 바뀌면(빙의, 빙의 해제, 클라이언트의 Controller 복제) 카메라 랙을 다시 정한다.
	virtual void NotifyControllerChanged() override;

	// 내가 조종하지 않는 캐릭터(관전 대상)만 카메라 랙을 켠다. 네트워크 보정 때 캡슐은 순간이동하고 메시만 부드럽게 따라와서, 관전 화면에 지터링이 생긴다.
	void UpdateCameraLag();

public:
	// 이동 시 캡슐과 함께 충돌 검사할 변신 몸 (사람 모습이면 캡슐이 충돌을 맡으므로 nullptr)
	// 서버/클라 모두 같은 값이 나오도록 리플리케이트되는 값만 보고 판단
	virtual UPrimitiveComponent* GetDisguiseBodyComponent() const;

	// 다른 캐릭터가 이 캐릭터 위에 올라서 있을 수 있는가. 기본은 false: 올라서면 엔진이 튕겨 내서 미끄러지게 한다.
	// 물체로 변신한 학생만 true (AStudentCharacter)
	virtual bool CanBeBaseForCharacter(APawn* Pawn) const override;

protected:
	// 지금 동물로 변신한 상태인가. 서버/클라 모두 같은 값이 나오도록 리플리케이트되는 값만 보고 판단
	bool IsAnimalForm() const;

protected:
	virtual void SetActorComponentSetting();

public:
	FORCEINLINE USpringArmComponent* GetSpringArmComponent() const { return SpringArm; };
	FORCEINLINE UCameraComponent* GetCameraComponent() const { return Camera; };
	FORCEINLINE USkillCooldownComponent* GetSkillCooldownComponent() const { return SkillCooldownComponent; };

public:
	// 변신 외형 설정. 서버에서만 호출한다. (클라이언트에서 호출하면 무시되며, 값은 복제로 반영된다)
	void SetPlayerSkeletalMeshVisibility(bool bIsVisible);
	void SetPlayerAnimalDisguiseData(const FAnimalDisguiseData& AnimalDisguiseData);
	void SetNicknameLocation(const FVector& NewNicknameLocation);

	void SetCharacterVisibility();
	// 준비 시간에서의 충돌 부분 처리하는 함수 (교수↔학생은 서로의 이동을 무시, 같은 역할끼리는 그대로 충돌)
	void ApplyPreparationCollision();
	// 로컬 플레이어 시점 기준으로 이 캐릭터의 닉네임 표시 여부를 현재 상태에서 다시 계산
	void SetNicknameVisibility();

	bool IsSeparatedFromLocalViewer() const;

	void SetPlayerWalkSpeed(float NewWalkSpeed);
	void SetPlayerRunSpeed(float NewRunSpeed);
	void ResetPlayerSpeed();

	// 미니게임 시작 시 달리기를 강제로 멈춰야 함. 그렇지 않으면 미니게임 종료 시 달리기 상태가 유지됨.
	void ForceStopRunning();

	// 떨어졌을때 시작지점으로 되돌아가는 함수
	void ReturnToStartPoint();

	void EnablePawn();
	void DisablePawn();

protected:
	// 캐릭터끼리의 충돌 설정을 지금 모습에 맞게 적용한다. 서버와 모든 클라이언트가 같은 값으로 판정하도록, 복제된 상태(bIsSkeletalMeshVisible 등)만 보고 정한다.
	//  - 사람 모습: 캡슐만 다른 캐릭터와 부딪힌다. (스켈레탈 메시는 Pawn을 무시)
	//  - 동물 모습: 캡슐과 스켈레탈 메시(Physics Asset)가 부딪힌다.
	//  - 물체 모습: 스켈레탈 메시가 숨겨지므로 충돌을 끄고, 캡슐도 다른 캐릭터를 무시한다. (스태틱 메시만 부딪힘)
	// 변신 형태가 바뀌어 충돌 모양이 달라질 때마다 다시 호출한다.
	virtual void ApplyBodyCollision();

	// 물체 모습이면 캡슐 크기를 메시에 맞춰 정하고 true를 돌려준다. (AStudentCharacter) 그 외에는 false: 캡슐은 PlayerCapsuleRadius/Height를 따른다.
	// 복제되는 값(bIsSkeletalMeshVisible, DisguiseStaticMesh)만 보고 정하므로 서버와 모든 클라이언트가 같은 크기가 된다.
	virtual bool GetObjectBodyCapsuleSize(float& OutRadius, float& OutHalfHeight) const;

	// 지금 모습에 맞는 캡슐 크기로 맞춘다. 물체 모습으로 바뀔 때 메시에 맞춘 크기로 줄이고, 물체 모습을 벗으면 원래 크기(PlayerCapsule*)로 되돌린다.
	// ApplyBodyCollision이 가장 먼저 부른다. 캡슐 크기에 따라 충돌 검사가 달라지므로, 튕겨내기(EjectOverlappingCharacters)가 새 캡슐로 겹침을 보도록 그보다 앞서야 한다.
	void UpdateCapsuleSize();

	// 캡슐 크기를 바꾼다. 발바닥 높이가 그대로이도록 중심을 옮긴다.
	void ApplyCapsuleSize(float Radius, float HalfHeight);

	// 새 캡슐에 몸이 겹쳤거나 이 캐릭터 위에 서 있던 다른 플레이어를 바깥쪽으로 튕겨 낸다. 물체 변신을 풀어서 캡슐이 다시 생길 때 부른다. (서버만)
	// 탑의 밑 플레이어가 변신을 풀면 위 플레이어가 새 캡슐 안에 들어오는데, 겹친 채로 남지 않게 한다. (준비 시간에 서로 부딪히지 않는 교수↔학생은 제외)
	void EjectOverlappingCharacters();

protected:
	/* Capsule Component & Skeletal Mesh Component */
	UFUNCTION()
	void OnRep_SetPlayerSkeletalMesh();

	UFUNCTION()
	void OnRep_SetSkeletalMeshVisibility();

	/* Nickname */
	UFUNCTION()
	void OnRep_SetNicknameLocation();

	/* Speed */
	// 서버가 바꾼 걷기/달리기 속도를 클라이언트의 이동 컴포넌트에도 반영한다. (MaxWalkSpeed는 복제되지 않는다)
	UFUNCTION()
	void OnRep_SetPlayerCurrentSpeed();

protected:
	// Current 걷기/달리기 속도를 이동 컴포넌트에 적용한다. 달리는지 여부는 이동 데이터(압축 플래그)로 서버에 전달된다.
	void ApplyCurrentSpeed();

	// 조종하는 머신에서 달리기 입력 여부를 이동 컴포넌트에 알린다.
	void SetWantsToRun(bool bInWantsToRun);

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

	UPROPERTY(Replicated)
	FVector PlayerSkeletalMeshLocation;

	UPROPERTY(Replicated)
	TObjectPtr<UClass> PlayerAnimInstance;

	UPROPERTY(Replicated)
	float PlayerCapsuleHeight;

	UPROPERTY(Replicated)
	float PlayerCapsuleRadius;

	/* Speed */
	UPROPERTY(ReplicatedUsing = OnRep_SetPlayerCurrentSpeed)
	float CurrentWalkSpeed;

	UPROPERTY(ReplicatedUsing = OnRep_SetPlayerCurrentSpeed)
	float CurrentRunSpeed;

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
	float DefaultWalkSpeed;
	float DefaultRunSpeed;
	float NicknameOffset;

	// 캡슐을 물체 크기에 맞춘 상태인가. (UpdateCapsuleSize) 맞춘 적이 있어야 물체 모습을 벗을 때 원래 크기로 되돌린다.
	bool bObjectCapsuleApplied = false;

	FVector StartLocation;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> ComponentsHiddenByPreparation;

#pragma region Cosmetic

public:
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayHitEffects(const FVector& HitImpactLocation) const;

protected:
	// 이 머신에서만 연기 이펙트 재생 (Multicast 안에서 호출)
	void SpawnSmokeEffect(const FVector& Location) const;

	// 피격, 변신 공용 연기 이펙트
	TObjectPtr<UParticleSystem> SmokeParticleSystem;

	// 수리검에 맞았을 때 재생하는 사운드. 맞은 위치에서 재생되며, 거리 감쇠는 사운드(SoundCue)에 지정한 Attenuation을 따른다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerCharacter|Cosmetic")
	TObjectPtr<USoundBase> HitSound;

#pragma endregion
};
