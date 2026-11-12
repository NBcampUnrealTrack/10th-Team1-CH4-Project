// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GameMapType.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GameSettingManager.generated.h"

UCLASS()
class NINJAACADEMY_API UGameSettingManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Player Count
	 * 인원 관련 설정
	 */

	// 최대 인원 수
	int32 MaxPlayerCount = 5;

	// 목표 교수 수
	int32 TargetProfessorCount = 2;

	/**
	 * Professor
	 * 교수 관련 설정
	 */

	// 교수의 공격 딜레이
	float ProfessorAttackCooldown = 3.0f;

	// 교수의 스킬 딜레이
	float ProfessorSkillCooldown = 30.f;

	/**
	 * Student
	 * 학생 관련 설정
	 */

	// 학생의 변신 딜레이
	float StudentDisguiseCooldown = 15.f;

	// 합격 최소 점수
	int32 MinPassScore = 50;

	/**
	 * Durtaion
	 * 게임 시간 관련 설정
	 */

	// 게임 준비 시간
	float PreparationDuration = 30.f;

	// 게임 플레이 시간
	float PlayDuration = 300.f;

	/**
	 * Map
	 * 맵 관련 설정
	 */

	// 게임 맵 종류
	EGameMapType GameMapType = EGameMapType::None;
};
