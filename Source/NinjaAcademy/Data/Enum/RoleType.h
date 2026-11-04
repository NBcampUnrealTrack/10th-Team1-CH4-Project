// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "RoleType.generated.h"

UENUM()
enum class ERoleType : uint8
{
	None UMETA(DisplayName = "미지정"),
	Student UMETA(DisplayName = "학생"),
	Professor UMETA(DisplayName = "교수")
};
