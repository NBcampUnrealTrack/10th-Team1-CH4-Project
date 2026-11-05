// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DisguisableInterface.generated.h"

class UDisguiseDataAsset;

UINTERFACE(MinimalAPI)
class UDisguisableInterface : public UInterface
{
	GENERATED_BODY()
};

class NINJAACADEMY_API IDisguisableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Disguise")
	bool CanDisguise(AActor* Player) const;

	UFUNCTION(BlueprintNativeEvent, Category = "Disguise")
	UDisguiseDataAsset* GetDisguiseDataAsset() const;
};
