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

// 교수가 학생 공격 맞춤 이벤트
DECLARE_MULTICAST_DELEGATE(FOnProfessorHitStudent);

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

	// 쿨타임 조기 종료 알림 (Broadcast)
	void NotifySkillCooldownReset(ESkillType Skill);

	/** 현재 쿨타임 상태 조회 (늦게 생긴 위젯용). 쿨타임 중이 아니면 false 반환
	 * @param OutEndServerTime: 다시 사용 가능해지는 서버 월드 시간 (NAServerTime 기준)
	 */
	bool GetSkillCooldown(ESkillType Skill, double& OutEndServerTime, float& OutDuration) const;

protected:
	// 맵 이동하여 새 PlayerController일 때 스킬 상태 초기화
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	// 조종하는 폰이 바뀌면(로비의 역할 변경, 탈락 등) 이전 폰의 쿨타임 표시를 지운다.
	// 쿨타임은 폰마다 따로 판정되므로(USkillCooldownComponent), 새 폰에는 이전 폰의 쿨타임이 없다.
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	// 모든 스킬의 쿨타임 상태를 지우고, bBroadcast면 위젯에도 알린다.
	void ResetSkillCooldowns(bool bBroadcast);

	// 폰 변경 이벤트를 구독한 컨트롤러
	TWeakObjectPtr<APlayerController> BoundPlayerController;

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

	// ==============================
	// 교수의 학생 공격
public:
	// 교수가 학생 공격 맞춤 알림 (Broadcast)
	void NotifyProfessorHitStudent();

public:
	// 교수가 학생 공격 맞춤 이벤트
	FOnProfessorHitStudent OnProfessorHitStudent;
};
