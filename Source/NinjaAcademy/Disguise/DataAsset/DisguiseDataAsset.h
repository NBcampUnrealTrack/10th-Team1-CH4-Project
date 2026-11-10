// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DisguiseDataAsset.generated.h"


UCLASS()
class NINJAACADEMY_API UDisguiseDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	FName DisguiseID;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	float DefaultSpeed = 300.0f;
};
