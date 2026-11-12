// Copyright OneBee Studios. All rights reserved.

#include "Manager/GameSettingManager.h"

bool UGameSettingManager::SetMaxPlayerCount(int32 NewMaxPlayerCount)
{
	if (CanSetMaxPlayerCount(NewMaxPlayerCount) == false)
	{
		UE_LOG(LogTemp, Warning,
			   TEXT("[GameSettingManager] MaxPlayerCount must be in [%d, %d] and keep TargetProfessorCount(%d) <= half (Requested: %d)"),
			   MinMaxPlayerCount, MaxMaxPlayerCount, TargetProfessorCount, NewMaxPlayerCount);
		return false;
	}

	MaxPlayerCount = NewMaxPlayerCount;
	return true;
}

bool UGameSettingManager::CanSetMaxPlayerCount(int32 NewMaxPlayerCount) const
{
	// 허용 범위(2 ~ 12) 밖이면 불가
	if (NewMaxPlayerCount < MinMaxPlayerCount || NewMaxPlayerCount > MaxMaxPlayerCount)
	{
		return false;
	}

	// 현재 교수 수가 학생 수보다 많아지게 되는 경우 불가
	if (TargetProfessorCount > NewMaxPlayerCount / 2)
	{
		return false;
	}

	return true;
}

bool UGameSettingManager::SetTargetProfessorCount(int32 NewTargetProfessorCount)
{
	if (CanSetTargetProfessorCount(NewTargetProfessorCount) == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameSettingManager] TargetProfessorCount must be in [%d, %d] (Requested: %d)"),
			   MinTargetProfessorCount, GetMaxAllowedProfessorCount(), NewTargetProfessorCount);
		return false;
	}

	TargetProfessorCount = NewTargetProfessorCount;
	return true;
}

bool UGameSettingManager::CanSetTargetProfessorCount(int32 NewTargetProfessorCount) const
{
	return NewTargetProfessorCount >= MinTargetProfessorCount
		&& NewTargetProfessorCount <= GetMaxAllowedProfessorCount();
}

bool UGameSettingManager::SetProfessorAttackCooldown(float NewProfessorAttackCooldown)
{
	if (!IsValidTimeValue(NewProfessorAttackCooldown, TEXT("ProfessorAttackCooldown")))
	{
		return false;
	}

	ProfessorAttackCooldown = NewProfessorAttackCooldown;
	return true;
}

bool UGameSettingManager::SetProfessorSkillCooldown(float NewProfessorSkillCooldown)
{
	if (!IsValidTimeValue(NewProfessorSkillCooldown, TEXT("ProfessorSkillCooldown")))
	{
		return false;
	}

	ProfessorSkillCooldown = NewProfessorSkillCooldown;
	return true;
}

bool UGameSettingManager::SetStudentDisguiseCooldown(float NewStudentDisguiseCooldown)
{
	if (!IsValidTimeValue(NewStudentDisguiseCooldown, TEXT("StudentDisguiseCooldown")))
	{
		return false;
	}

	StudentDisguiseCooldown = NewStudentDisguiseCooldown;
	return true;
}

bool UGameSettingManager::SetMinPassScore(int32 NewMinPassScore)
{
	if (NewMinPassScore < MinMinPassScore)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameSettingManager] MinPassScore must be >= %d (Requested: %d)"),
			   MinMinPassScore, NewMinPassScore);
		return false;
	}

	MinPassScore = NewMinPassScore;
	return true;
}

bool UGameSettingManager::SetPreparationDuration(float NewPreparationDuration)
{
	if (!IsValidTimeValue(NewPreparationDuration, TEXT("PreparationDuration")))
	{
		return false;
	}

	PreparationDuration = NewPreparationDuration;
	return true;
}

bool UGameSettingManager::SetPlayDuration(float NewPlayDuration)
{
	if (!IsValidTimeValue(NewPlayDuration, TEXT("PlayDuration")))
	{
		return false;
	}

	PlayDuration = NewPlayDuration;
	return true;
}

bool UGameSettingManager::IsValidTimeValue(float Value, const TCHAR* SettingName)
{
	// NaN도 걸러내기 위해 (Value > 0) 형태로 검사
	if (!(Value > 0.f))
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameSettingManager] %s must be > 0 (Requested: %f)"), SettingName, Value);
		return false;
	}

	return true;
}
