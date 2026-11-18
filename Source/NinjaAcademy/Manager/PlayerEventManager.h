// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/LocalPlayerSubsystem.h"

#include "PlayerEventManager.generated.h"

enum class ESkillType : uint8;

// 스킬 쿨타임 시작 이벤트
DECLARE_MULTICAST_DELEGATE_ThreeParams(
	FOnSkillCooldownStarted,
	ESkillType, // Skill
	double,     // EndServerTime (NAServerTime 기준)
	float       // Duration
);

// 스킬 쿨타임 조기 종료 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnSkillCooldownReset,
	ESkillType // Skill
);

// 조작 가이드 토글 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnKeyGuideToggled,
	bool // bExpanded
);

UCLASS()
class NINJAACADEMY_API UPlayerEventManager : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	// 이 액터를 조종하는 로컬 플레이어의 허브
	// 원격 플레이어 또는 AI면 nullptr 반환
	static UPlayerEventManager* Get(const AActor* Context);

	// ==============================
	// 스킬
public:
	/** 쿨타임 시작 알림 (상태 저장 후 Broadcast)
	 * @param EndServerTime: 다시 사용 가능해지는 서버 월드 시간 (NAServerTime 기준)
	 */
	void NotifySkillCooldownStarted(ESkillType Skill, double EndServerTime, float Duration);

	/** 쿨타임 시작 알림. 지금부터 Duration초 뒤에 끝나는 것으로 기록한다.
	 * @todo 서버 쿨타임(USkillCooldownComponent)으로 모두 옮기면 제거
	 */
	void NotifySkillCooldownStarted(ESkillType Skill, float Duration);

	// 쿨타임 조기 종료 알림 (Broadcast)
	void NotifySkillCooldownReset(ESkillType Skill);

	/** 현재 쿨타임 상태 조회 (늦게 생긴 위젯용). 쿨타임 중이 아니면 false 반환
	 * @param OutEndServerTime: 다시 사용 가능해지는 서버 월드 시간 (NAServerTime 기준)
	 */
	bool GetSkillCooldown(ESkillType Skill, double& OutEndServerTime, float& OutDuration) const;

protected:
	// 맵 이동하여 새 PlayerController일 때 스킬 상태 초기화
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

public:
	FOnSkillCooldownStarted OnSkillCooldownStarted;
	FOnSkillCooldownReset OnSkillCooldownReset;

protected:
	struct FSkillCooldownState
	{
		double EndServerTime = 0.0; // 스킬이 다시 사용 가능해지는 서버 월드 시간
		float Duration = 0.f;       // 스킬의 쿨타임 (늦게 생긴 위젯용)
	};

	// 서버 월드 시간 (NAServerTime 기준)
	double GetServerTime() const;

	TMap<ESkillType, FSkillCooldownState> SkillCooldowns;

	// ==============================
	// 조작 가이드
public:
	// 조작 가이드 확장 여부 반환
	FORCEINLINE bool IsKeyGuideExpanded() const { return bIsKeyGuideExpanded; };

	// 조작 가이드 토글
	void ToggleKeyGuide();

public:
	// 조작 가이드 토글 이벤트
	FOnKeyGuideToggled OnKeyGuideToggled;

protected:
	// 조작 가이드 확장 여부
	bool bIsKeyGuideExpanded = true;
};
