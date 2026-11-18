// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"
#include "Data/Enum/SkillType.h"

#include "SkillCooldownComponent.generated.h"

// 스킬 하나의 쿨타임 상태
USTRUCT()
struct FSkillCooldownEntry
{
	GENERATED_BODY()

public:
	// 쿨타임이 적용되는 스킬
	UPROPERTY()
	ESkillType Skill = ESkillType::None;

	// 다시 사용 가능해지는 서버 월드 시간 (NAServerTime 기준)
	UPROPERTY()
	double EndServerTime = 0.0;

	// 쿨타임 전체 길이 (UI progressbar 비율 계산용)
	UPROPERTY()
	float Duration = 0.f;
};

/**
 * 스킬 쿨타임을 서버에서 판정하는 컴포넌트
 *
 * - 서버: TryStartCooldown(확인 + 시작) 또는 IsOnCooldown / StartCooldown(확인과 시작 시점이 다른 경우)으로 판정한다.
 *         판정 결과는 이 캐릭터를 조종하는 클라이언트에게만 복제된다.
 * - 소유 클라이언트: 서버 응답을 기다리지 않고 UI를 먼저 갱신하려면 PredictCooldown을 쓴다.
 *         서버 값이 도착하면 예측을 버리고, 서버가 요청을 거부하면 서버 상태로 되돌린다.
 * - 쿨타임이 바뀌면 로컬 플레이어의 UPlayerEventManager에 알려 스킬 슬롯 위젯이 갱신된다.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NINJAACADEMY_API USkillCooldownComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkillCooldownComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/* Server */
public:
	// 쿨타임 중이 아니면 Duration만큼 쿨타임을 시작하고 true 반환
	// 쿨타임 중이면 시작하지 않고, 소유 클라이언트의 예측을 서버 상태로 되돌린 뒤 false 반환
	bool TryStartCooldown(ESkillType Skill, float Duration);

	// 확인 없이 Duration만큼 쿨타임을 시작한다. 진행 중인 쿨타임은 덮어쓴다.
	void StartCooldown(ESkillType Skill, float Duration);

	// 쿨타임을 즉시 끝낸다.
	void ResetCooldown(ESkillType Skill);

	// 쿨타임 외의 이유(게임 단계, 검증 실패 등)로 요청을 거부했을 때 호출. 소유 클라이언트의 예측을 서버 상태로 되돌린다.
	void RejectPrediction(ESkillType Skill);

	/* Owning Client */
public:
	// 서버 응답 전에 쿨타임이 시작된 것으로 보고 UI를 먼저 갱신한다.
	// 서버(리슨 서버 호스트)는 바로 판정하므로 아무것도 하지 않는다.
	void PredictCooldown(ESkillType Skill, float Duration);

	/* Common */
public:
	// 쿨타임 중인지 여부
	// 서버: 서버 기록으로 판정. 원격 클라이언트의 캐릭터에만 ServerTolerance를 적용
	// 소유 클라이언트: 복제된 서버 기록과 예측 중 하나라도 진행 중이면 true
	bool IsOnCooldown(ESkillType Skill) const;

protected:
	UFUNCTION()
	void OnRep_Cooldowns(const TArray<FSkillCooldownEntry>& OldCooldowns);

	// 서버가 요청을 거부했을 때 소유 클라이언트의 예측을 지우고 서버 상태를 알린다.
	UFUNCTION(Client, Reliable)
	void ClientResyncCooldown(ESkillType Skill, double EndServerTime, float Duration);

private:
	const FSkillCooldownEntry* FindCooldown(ESkillType Skill) const;

	FSkillCooldownEntry& FindOrAddCooldown(ESkillType Skill);

	// 로컬 플레이어의 스킬 슬롯 UI에 알린다. 원격 플레이어의 캐릭터면 아무것도 하지 않는다.
	void NotifyLocalUI(ESkillType Skill, double EndServerTime, float Duration) const;

	bool HasOwnerAuthority() const;

	double GetServerTime() const;

protected:
	// 클라이언트와의 시간 오차를 흡수하는 여유 시간(초). 서버는 쿨타임이 이만큼 남았으면 끝난 것으로 본다.
	UPROPERTY(EditDefaultsOnly, Category = "SkillCooldown", meta = (ClampMin = "0.0"))
	float ServerTolerance = 0.1f;

private:
	// 서버가 판정한 쿨타임. 이 캐릭터를 조종하는 클라이언트에게만 복제한다.
	// 스킬별로 한 번 추가되면 지우지 않고 값만 갱신한다. (OnRep에서 이전 값과 스킬 단위로 비교하기 위함)
	UPROPERTY(ReplicatedUsing = OnRep_Cooldowns)
	TArray<FSkillCooldownEntry> Cooldowns;

	// 소유 클라이언트가 서버 응답 전에 예측한 쿨타임. 복제하지 않는다.
	TMap<ESkillType, FSkillCooldownEntry> PredictedCooldowns;
};
