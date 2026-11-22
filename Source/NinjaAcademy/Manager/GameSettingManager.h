// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GameMapType.h"
#include "Data/Struct/NAEditableData.h"
#include "Data/Struct/NASystemData.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GameSettingManager.generated.h"

class UNADataAsset;
/**
 * 게임 설정 값을 보관하는 서브시스템
 * 모든 Setter는 제약을 만족하지 않는 값이면 변경하지 않고 false를 반환한다.
 */
UCLASS()
class NINJAACADEMY_API UGameSettingManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UGameSettingManager();

public:
	// 플레이어 걷는 속도
	FORCEINLINE float GetWalkSpeed() const { return NASystemData.WalkSpeed; }
	// 플레이어 달리는 속도
	FORCEINLINE float GetRunSpeed() const { return NASystemData.RunSpeed; }
	// 학생이 위치 고정 중 A/D로 제자리에서 회전하는 속도 (초당 도)
	FORCEINLINE float GetPositionLockTurnRate() const { return NASystemData.PositionLockTurnRate; }

	// 밟고 있는 플레이어가 움직이면 떨어질지 여부
	FORCEINLINE bool IsKnockOffFromMovingPlayer() const { return NASystemData.bKnockOffFromMovingPlayer; }
	// 밑 플레이어가 이 속도(cm/s)보다 빠르게 움직이면 "움직인다"고 본다. (정지 직전의 미세한 속도로 떨어지지 않게)
	FORCEINLINE float GetKnockOffBaseSpeed() const { return NASystemData.KnockOffBaseSpeed; }
	// 튕겨 낼 때 밑 플레이어가 움직이는 반대 방향으로 미는 속도(cm/s). 밑 플레이어 위를 벗어날 만큼 커야 다시 올라서지 않는다.
	FORCEINLINE float GetKnockOffPushSpeed() const { return NASystemData.KnockOffPushSpeed; }
	// 튕겨 낼 때 위로 띄우는 속도(cm/s). 0이면 바로 다시 밑 플레이어 위에 착지하므로 0보다 커야 한다.
	FORCEINLINE float GetKnockOffHopSpeed() const { return NASystemData.KnockOffHopSpeed; }

	// 플레이어 닉네임 최대 길이 (한글 2, 영문/숫자 1로 계산한 가중치 합)
	FORCEINLINE int32 GetNicknameMaxWeight() const { return NASystemData.NicknameMaxWeight; }
	// 플레이어 닉네임 머리 기준 위치
	FORCEINLINE float GetNicknameOffset() const { return NASystemData.NicknameOffset; }
	// 플레이어 닉네임이 보이는 최대 거리 (카메라 기준, 0 이하면 제한 없음)
	FORCEINLINE float GetNicknameMaxVisibleDistance() const { return NASystemData.NicknameMaxVisibleDistance; }

	// 공격 사거리
	FORCEINLINE float GetAttackRange() const { return NASystemData.AttackRange; }
	// 공격 판정 반지름 (궤적에서 이 거리 안의 대상도 맞음)
	FORCEINLINE float GetAttackHitRadius() const { return NASystemData.AttackHitRadius; }

	// 백안 알림이 화면에 남아 있는 시간(초)
	FORCEINLINE float GetByakuganNoticeDuration() const { return NASystemData.ByakuganNoticeDuration; }
	// 학생 스모크 이펙트
	FORCEINLINE TObjectPtr<UParticleSystem> GetSmokeParticleSystem() const { return NASystemData.SmokeParticleSystem; }

	// 모든 플레이어 준비 후 시작까지 걸리는 시간
	FORCEINLINE int32 GetLobbyCountdownDuration() const { return NASystemData.LobbyCountdownDuration; }

	// 맵 로드 후 로딩 화면을 최소한 유지하는 시간(초)
	FORCEINLINE float GetLoadingScreenMinHoldTime() const { return NASystemData.LoadingScreenMinHoldTime; }
	// 맵 로드 후 로딩 화면을 유지하는 최대 시간(초)
	FORCEINLINE float GetLoadingScreenMaxHoldTime() const { return NASystemData.LoadingScreenMaxHoldTime; }

	// 설정 메뉴 마우스 감도 배율 범위
	FORCEINLINE float GetMinMouseSensitivity() const { return NASystemData.MinMouseSensitivity; }
	FORCEINLINE float GetMaxMouseSensitivity() const { return NASystemData.MaxMouseSensitivity; }

	/**
	 * Player Count
	 * 인원 관련 설정
	 */

	// 최대 인원 수 (2 ~ 12)
	FORCEINLINE int32 GetMaxPlayerCount() const { return NAEditableData.MaxPlayerCount; }

	// 최대 인원 수 변경 (2 ~ 12)
	// 현재 목표 교수 수가 새 최대 인원 수의 절반을 넘게 되면 변경하지 않는다. (교수 수를 먼저 줄여야 함)
	bool SetMaxPlayerCount(int32 NewMaxPlayerCount);

	// 최대 인원 수를 해당 값으로 변경할 수 있는지 여부
	bool CanSetMaxPlayerCount(int32 NewMaxPlayerCount) const;

	// 목표 교수 수
	FORCEINLINE int32 GetTargetProfessorCount() const { return NAEditableData.TargetProfessorCount; }

	// 목표 교수 수 변경 (최소 1, 최대 인원 수의 절반 이하)
	bool SetTargetProfessorCount(int32 NewTargetProfessorCount);

	// 목표 교수 수를 해당 값으로 변경할 수 있는지 여부
	bool CanSetTargetProfessorCount(int32 NewTargetProfessorCount) const;

	// 현재 최대 인원 수에서 허용되는 목표 교수 수의 최댓값 (학생보다 많을 수 없음)
	int32 GetMaxAllowedProfessorCount() const { return NAEditableData.MaxPlayerCount / 2; }

	/**
	 * Professor
	 * 교수 관련 설정
	 */

	// 교수의 공격 딜레이
	FORCEINLINE float GetProfessorAttackCooldown() const { return NAEditableData.ProfessorAttackCooldown; }
	bool SetProfessorAttackCooldown(float NewProfessorAttackCooldown);

	// 교수의 스킬 딜레이
	FORCEINLINE float GetProfessorSkillCooldown() const { return NAEditableData.ProfessorSkillCooldown; }
	bool SetProfessorSkillCooldown(float NewProfessorSkillCooldown);

	/**
	 * Student
	 * 학생 관련 설정
	 */

	// 학생의 변신 딜레이
	FORCEINLINE float GetStudentDisguiseCooldown() const { return NAEditableData.StudentDisguiseCooldown; }
	bool SetStudentDisguiseCooldown(float NewStudentDisguiseCooldown);

	// 학생의 미니게임 시간
	FORCEINLINE float GetStudentMiniGameDuration() const { return NAEditableData.MiniGameDuration; }
	bool SetStudentMiniGameDuration(float NewStudentMiniGameDuration);

	// 학생의 커맨드 개수의 상한
	FORCEINLINE int32 GetStudentMaxCommandLength() const { return NAEditableData.MaxCommandLength; }
	bool SetStudentMaxCommandLength(int32 NewStudentMaxCommandLength);

	// 합격 최소 점수 (0 이상)
	FORCEINLINE int32 GetMinPassScore() const { return NAEditableData.MinPassScore; }
	bool SetMinPassScore(int32 NewMinPassScore);

	/**
	 * Duration
	 * 게임 시간 관련 설정
	 */

	// 게임 준비 시간
	FORCEINLINE float GetPreparationDuration() const { return NAEditableData.PreparationDuration; }
	bool SetPreparationDuration(float NewPreparationDuration);

	// 게임 플레이 시간
	FORCEINLINE float GetPlayDuration() const { return NAEditableData.PlayDuration; }
	bool SetPlayDuration(float NewPlayDuration);

	/**
	 * Map
	 * 맵 관련 설정
	 */

	// 게임 맵 종류
	FORCEINLINE EGameMapType GetGameMapType() const { return GameMapType; }
	void SetGameMapType(EGameMapType NewGameMapType) { GameMapType = NewGameMapType; }

	// 설정 전체 겟터
	FORCEINLINE const FNAEditableData& GetEditableData() const { return NAEditableData; }

protected:
	// 시간 관련 값(딜레이, 게임 시간)이 0보다 큰지 검사
	static bool IsValidTimeValue(float Value, const TCHAR* SettingName);

	/**
	 * Map
	 * 맵 관련 설정
	 */

	// 게임 맵 종류
	EGameMapType GameMapType = EGameMapType::None;

protected:
	UPROPERTY()
	FNASystemData NASystemData;
	UPROPERTY()
	FNAEditableData NAEditableData;
};
