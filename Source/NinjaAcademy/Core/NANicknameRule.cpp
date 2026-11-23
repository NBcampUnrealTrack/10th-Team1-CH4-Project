// Copyright OneBee Studios. All rights reserved.

#include "Core/NANicknameRule.h"

#include "Engine/GameInstance.h"
#include "Manager/GameSettingManager.h"

namespace NANicknameRule
{
int32 GetMaxWeight(const UGameInstance* GameInstance)
{
	if (IsValid(GameInstance))
	{
		if (const UGameSettingManager* Settings = GameInstance->GetSubsystem<UGameSettingManager>())
		{
			const int32 Max = Settings->GetNicknameMaxWeight();
			if (Max > 0)
			{
				return Max;
			}
		}
	}

	return DefaultMaxWeight;
}

FString Sanitize(const UGameInstance* GameInstance, const FString& Str)
{
	return Sanitize(Str, GetMaxWeight(GameInstance));
}

FString SanitizeOrDefault(const UGameInstance* GameInstance, const FString& Str)
{
	return SanitizeOrDefault(Str, GetMaxWeight(GameInstance));
}
} // namespace NANicknameRule
