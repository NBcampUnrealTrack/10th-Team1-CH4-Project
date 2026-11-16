// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIAnimalState.generated.h"

UENUM(BlueprintType)
enum class EAIAnimalState : uint8
{
	Idle		UMETA(DisplayName = "Idle"),
	Patrol		UMETA(DisplayName = "Patrol"),
	Cry			UMETA(DisplayName = "Cry"),
	Hi			UMETA(DisplayName = "Hi"),
	Choose	UMETA(DisplayName = "Choose")
};
