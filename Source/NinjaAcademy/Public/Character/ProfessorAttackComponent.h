// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "ProfessorAttackComponent.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class USoundBase;
struct FCollisionQueryParams;
struct FHitResult;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NINJAACADEMY_API UProfessorAttackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProfessorAttackComponent();

	virtual void BeginPlay() override;

	// 이펙트가 날아가는 동안에만 틱이 켜진다.
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 공격 요청. 서버가 게임 단계, 카메라 위치/방향, 쿨타임을 검증한 뒤 공격한다.
	// 리슨 서버 호스트도 같은 함수를 호출한다. (서버에서 호출하면 RPC 없이 바로 실행됨)
	UFUNCTION(Server, Reliable)
	void ServerTryAttack(FVector_NetQuantize CamLocation, FVector_NetQuantizeNormal CamDirection);

	// 수리검이 Start에서 End로 날아가는 이펙트를 모든 머신에서 재생한다.
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayShotEffect(const FVector& Start, const FVector& End);

	// 교수의 공격이 학생을 맞춤 이벤트를 교수 클라이언트에 알린다.
	UFUNCTION(Client, Reliable)
	void ClientNotifyStudentHit();

	// 로컬 플레이어의 카메라 시점으로 서버에 공격을 요청한다. 쿨타임 예측과 몽타주는 호출하는 쪽(ProfessorCharacter)에서 처리한다.
	void Fire();

	// 지금 공격할 수 있는지 여부 (게임 단계 + 쿨타임)
	// 서버에서는 판정에, 소유 클라이언트에서는 불필요한 요청을 거르는 데 쓴다.
	bool CanAttack() const;

	UFUNCTION(BlueprintCallable)
	FORCEINLINE float GetAttackRange() const { return AttackRange; }

	UFUNCTION(BlueprintCallable)
	void SetAttackRange(const float InAttackRange);

	FORCEINLINE float GetAttackCooldown() const { return AttackCooldown; }

private:
	// 검증을 통과한 공격을 실제로 처리한다. 서버에서만 호출한다.
	void DoShot(const FVector& CamLocation, const FVector& CamDirection);

	// 수리검 궤적(Start에서 Direction으로 BlockDistance까지)을 AttackHitRadius 반지름의 구로 쓸어서, 가장 가까운 대상을 찾는다.
	bool FindSweepTarget(const FVector& Start, const FVector& Direction, float BlockDistance, const FCollisionQueryParams& Params, FHitResult& OutHit) const;

	// 구 판정으로 맞힐 수 있는 대상인지 (탈락하지 않은 학생, 허수아비)
	static bool IsSweepTarget(const AActor* Actor);

	// 수리검에 맞은 액터를 처리한다. 대상이 아니면(벽, 동물 등) 아무것도 하지 않는다.
	void ApplyShotHit(AActor* HitActor, const FVector& HitLocation);

	// 공격할 수 있는 게임 단계인지 (로비, 플레이)
	bool IsAttackablePhase() const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 수리검 궤적 이펙트
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<UNiagaraSystem> ShotTrailEffect;

	// 이펙트가 날아가는 속도(cm/s)
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic", meta = (ClampMin = "1.0"))
	float ShotEffectSpeed = 7000.f;

	// 이펙트가 날아가는 최소 시간(초). 가까운 대상은 거리가 짧아 비행 시간이 너무 짧아지므로, 이 시간 아래로는 내려가지 않는다.
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic", meta = (ClampMin = "0.0"))
	float ShotEffectMinDuration = 0.2f;

	// 수리검을 던질 때 재생하는 사운드. 교수 위치(Start)에서 재생되며, 거리 감쇠는 사운드(SoundCue)에 지정한 Attenuation을 따른다.
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> ShotSound;

private:
	// 날아가는 중인 수리검 이펙트
	struct FShotEffect
	{
		TWeakObjectPtr<UNiagaraComponent> Effect;
		FVector Start = FVector::ZeroVector;
		FVector End = FVector::ZeroVector;
		float Elapsed = 0.f;
		float Duration = 0.f;
	};

	TArray<FShotEffect> ActiveShotEffects;

	float AttackRange;

	// 공격 판정 반지름(cm). 궤적에서 이 거리 안의 대상도 맞는다. 0 이하면 라인 트레이스만 쓴다. (서버 판정용)
	float AttackHitRadius = 0.f;

	// 공격 쿨타임(초). 서버는 판정에, 소유 클라이언트는 쿨타임 UI 예측에 쓴다.
	float AttackCooldown = 0.f;
};
