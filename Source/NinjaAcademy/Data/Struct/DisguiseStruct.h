// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "DisguiseStruct.generated.h"

USTRUCT(BlueprintType)
struct FAnimalDisguiseData
{
	GENERATED_USTRUCT_BODY()

public:
	USkeletalMesh* SkeletalMesh;
	UClass* AnimClass;
	float CollisionHeight;
	float CollisionRadius;
};

USTRUCT(BlueprintType)
struct FObjectDisguiseData
{
	GENERATED_USTRUCT_BODY()

public:
	UStaticMesh* StaticMesh;
	float ZLocation;
	float CollisionHeight;
	float CollisionRadius;
};
