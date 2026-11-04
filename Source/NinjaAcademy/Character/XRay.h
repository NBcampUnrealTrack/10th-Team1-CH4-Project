// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "XRay.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UXRay : public UInterface
{
	GENERATED_BODY()
};

/**
 * 투시 대상 액터에서 CustomStencil 켜는 걸 구현.
 */
class NINJAACADEMY_API IXRay
{
	GENERATED_BODY()

public:
	virtual void ActivateXRay() = 0;
	virtual void DeactivateXRay() = 0;
};
