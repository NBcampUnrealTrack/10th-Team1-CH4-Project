// Copyright OneBee Studios. All rights reserved.

#include "Manager/GameSettingManager.h"

#include "Data/DataAsset/NADataAsset.h"

UGameSettingManager::UGameSettingManager()
{
	static ConstructorHelpers::FObjectFinder<UNADataAsset> Finder(TEXT("/Game/NinjaAcademy/Data/DataAsset/DA_NADataAsset.DA_NADataAsset"));
	if (Finder.Succeeded())
	{
		UNADataAsset* NADataAsset = Finder.Object;

		if (IsValid(NADataAsset))
		{
			NASystemData = NADataAsset->GetNASystemData();
			NAEditableData = NADataAsset->GetNAEditableData();
		}
	}
}

void UGameSettingManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	/*const TSoftObjectPtr<UNADataAsset> SoftPtr(
		FSoftObjectPath(TEXT("/Game/NinjaAcademy/Data/DataAsset/DA_NADataAsset.DA_NADataAsset")));

	UNADataAsset* NADataAsset = SoftPtr.LoadSynchronous();

	if (IsValid(NADataAsset))
	{
		NASystemData = NADataAsset->GetNASystemData();
		NAEditableData = NADataAsset->GetNAEditableData();
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Black, TEXT("No DATA Asset"));
	}*/
}

bool UGameSettingManager::SetMaxPlayerCount(int32 NewMaxPlayerCount)
{
	if (CanSetMaxPlayerCount(NewMaxPlayerCount) == false)
	{
		UE_LOG(LogTemp, Warning,
			   TEXT("[GameSettingManager] MaxPlayerCount must be in [%d, %d] and keep TargetProfessorCount(%d) <= half (Requested: %d)"),
			   NASystemData.MinMaxPlayerCount, NASystemData.MaxMaxPlayerCount, NAEditableData.TargetProfessorCount, NewMaxPlayerCount);
		return false;
	}

	NAEditableData.MaxPlayerCount = NewMaxPlayerCount;
	return true;
}

bool UGameSettingManager::CanSetMaxPlayerCount(int32 NewMaxPlayerCount) const
{
	// 허용 범위(2 ~ 12) 밖이면 불가
	if (NewMaxPlayerCount < NASystemData.MinMaxPlayerCount || NewMaxPlayerCount > NASystemData.MaxMaxPlayerCount)
	{
		return false;
	}

	// 현재 교수 수가 학생 수보다 많아지게 되는 경우 불가
	if (NAEditableData.TargetProfessorCount > NewMaxPlayerCount / 2)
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
			   NASystemData.MinTargetProfessorCount, GetMaxAllowedProfessorCount(), NewTargetProfessorCount);
		return false;
	}

	NAEditableData.TargetProfessorCount = NewTargetProfessorCount;
	return true;
}

bool UGameSettingManager::CanSetTargetProfessorCount(int32 NewTargetProfessorCount) const
{
	return NewTargetProfessorCount >= NASystemData.MinTargetProfessorCount && NewTargetProfessorCount <= GetMaxAllowedProfessorCount();
}

bool UGameSettingManager::SetProfessorAttackCooldown(float NewProfessorAttackCooldown)
{
	if (!IsValidTimeValue(NewProfessorAttackCooldown, TEXT("ProfessorAttackCooldown")))
	{
		return false;
	}

	NAEditableData.ProfessorAttackCooldown = NewProfessorAttackCooldown;
	return true;
}

bool UGameSettingManager::SetProfessorSkillCooldown(float NewProfessorSkillCooldown)
{
	if (!IsValidTimeValue(NewProfessorSkillCooldown, TEXT("ProfessorSkillCooldown")))
	{
		return false;
	}

	NAEditableData.ProfessorSkillCooldown = NewProfessorSkillCooldown;
	return true;
}

bool UGameSettingManager::SetStudentDisguiseCooldown(float NewStudentDisguiseCooldown)
{
	if (!IsValidTimeValue(NewStudentDisguiseCooldown, TEXT("StudentDisguiseCooldown")))
	{
		return false;
	}

	NAEditableData.StudentDisguiseCooldown = NewStudentDisguiseCooldown;
	return true;
}

bool UGameSettingManager::SetStudentMiniGameDuration(float NewStudentMiniGameDuration)
{
	if (NewStudentMiniGameDuration < 0.f)
	{
		return false;
	}

	NAEditableData.MiniGameDuration = NewStudentMiniGameDuration;
	return true;
}

bool UGameSettingManager::SetStudentMaxCommandLength(int32 NewStudentMaxCommandLength)
{
	if (NewStudentMaxCommandLength < 0)
	{
		return false;
	}

	NAEditableData.MaxCommandLength = NewStudentMaxCommandLength;
	return true;
}

bool UGameSettingManager::SetStudentWrongInputLockDuration(float NewStudentWrongInputLockDuration)
{
	if (NewStudentWrongInputLockDuration < 0.f)
	{
		return false;
	}

	NAEditableData.WrongInputLockDuration = NewStudentWrongInputLockDuration;
	return true;
}

bool UGameSettingManager::SetMinPassScore(int32 NewMinPassScore)
{
	if (NewMinPassScore < NASystemData.MinMinPassScore)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameSettingManager] MinPassScore must be >= %d (Requested: %d)"),
			   NASystemData.MinMinPassScore, NewMinPassScore);
		return false;
	}

	NAEditableData.MinPassScore = NewMinPassScore;
	return true;
}

bool UGameSettingManager::SetPreparationDuration(float NewPreparationDuration)
{
	if (!IsValidTimeValue(NewPreparationDuration, TEXT("PreparationDuration")))
	{
		return false;
	}

	NAEditableData.PreparationDuration = NewPreparationDuration;
	return true;
}

bool UGameSettingManager::SetPlayDuration(float NewPlayDuration)
{
	if (!IsValidTimeValue(NewPlayDuration, TEXT("PlayDuration")))
	{
		return false;
	}

	NAEditableData.PlayDuration = NewPlayDuration;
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
