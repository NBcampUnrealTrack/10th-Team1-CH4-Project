// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "PlayerFormType.generated.h"

UENUM()
enum class EPlayerFormType : uint8
{
	None UMETA(DisplayName = "미지정"),
	Student UMETA(DisplayName = "학생"),
	Professor UMETA(DisplayName = "교수"),
	Animal UMETA(DisplayName = "동물"),
	Object UMETA(DisplayName = "사물"),
};
