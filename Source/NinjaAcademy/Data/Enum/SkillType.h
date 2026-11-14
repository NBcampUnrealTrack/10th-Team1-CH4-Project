// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class ESkillType : uint8
{
	// 학생
	Disguise UMETA(DisplayName = "변신술"),
	Cry UMETA(DisplayName = "울음소리"),

	// 교수
	Attack UMETA(DisplayName = "공격"),
	XRay UMETA(DisplayName = "투시"),
};
