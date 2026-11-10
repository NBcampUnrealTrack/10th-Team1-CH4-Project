// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Highlightable.generated.h"

UINTERFACE(MinimalAPI)
class UHighlightable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 액터의 윤곽선을 강조하는 기능을 제공하는 인터페이스.
 * 상호작용이 가능한 액터에서 구현해야 함.
 */
class NINJAACADEMY_API IHighlightable
{
	GENERATED_BODY()

public:
	virtual void HighlightActor() = 0;
	virtual void UnHighlightActor() = 0;
};
