// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Struct/NAEditableData.h"
#include "Data/Struct/NASystemData.h"
#include "Engine/DataAsset.h"

#include "NADataAsset.generated.h"

UCLASS()
class NINJAACADEMY_API UNADataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	FORCEINLINE FNASystemData GetNASystemData() const { return NASystemData; }
	FORCEINLINE FNAEditableData GetNAEditableData() const { return NAEditableData; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NADataAsset")
	FNASystemData NASystemData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NADataAsset")
	FNAEditableData NAEditableData;
};
