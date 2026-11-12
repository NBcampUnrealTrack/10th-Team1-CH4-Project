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

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

public:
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

	// 학생의 변신 딜레이
	FORCEINLINE float GetStudentWrongInputLockDuration() const { return NAEditableData.WrongInputLockDuration; }
	bool SetStudentWrongInputLockDuration(float NewStudentWrongInputLockDuration);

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

	// public:
	//	// 최소 최대 인원 수
	//	static constexpr int32 MinMaxPlayerCount = 2;
	//
	//	// 최대 최대 인원 수
	//	static constexpr int32 MaxMaxPlayerCount = 12;
	//
	//	// 최소 목표 교수 수
	//	static constexpr int32 MinTargetProfessorCount = 1;
	//
	//	// 최소 합격 점수
	//	static constexpr int32 MinMinPassScore = 0;

protected:
	// 시간 관련 값(딜레이, 게임 시간)이 0보다 큰지 검사
	static bool IsValidTimeValue(float Value, const TCHAR* SettingName);

	// protected:
	//	/**
	//	 * Player Count
	//	 * 인원 관련 설정
	//	 */
	//
	//	// 최대 인원 수
	//	int32 MaxPlayerCount = 5;
	//
	//	// 목표 교수 수
	//	int32 TargetProfessorCount = 2;
	//
	//	/**
	//	 * Professor
	//	 * 교수 관련 설정
	//	 */
	//
	//	// 교수의 공격 딜레이
	//	float ProfessorAttackCooldown = 3.0f;
	//
	//	// 교수의 스킬 딜레이
	//	float ProfessorSkillCooldown = 30.f;
	//
	//	/**
	//	 * Student
	//	 * 학생 관련 설정
	//	 */
	//
	//	// 학생의 변신 딜레이
	//	float StudentDisguiseCooldown = 15.f;
	//
	//	// 합격 최소 점수
	//	int32 MinPassScore = 50;
	//
	//	/**
	//	 * Duration
	//	 * 게임 시간 관련 설정
	//	 */
	//
	//	// 게임 준비 시간
	//	float PreparationDuration = 30.f;
	//
	//	// 게임 플레이 시간
	//	float PlayDuration = 300.f;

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
