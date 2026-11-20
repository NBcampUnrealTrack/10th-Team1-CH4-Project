// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class ESkillType : uint8
{
	None UMETA(DisplayName = "미지정"),

	// 학생
	Disguise UMETA(DisplayName = "변신술"),
	Undisguise UMETA(DisplayName = "변신 해제"),
	Cry UMETA(DisplayName = "울음소리"),
	Hi UMETA(DisplayName = "인사"),

	// 교수
	Attack UMETA(DisplayName = "공격"),
	XRay UMETA(DisplayName = "투시"),
};
