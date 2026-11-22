// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GraphicsQuality.generated.h"

// 전반적인 그래픽 퀄리티. 값은 엔진 Scalability 단계(0 = 낮음 ~ 3 = 최상)와 같다.
UENUM(BlueprintType)
enum class EGraphicsQuality : uint8
{
	Low = 0 UMETA(DisplayName = "낮음"),
	Medium = 1 UMETA(DisplayName = "중간"),
	High = 2 UMETA(DisplayName = "높음"),
	Epic = 3 UMETA(DisplayName = "최상"),

	Count UMETA(Hidden)
};
