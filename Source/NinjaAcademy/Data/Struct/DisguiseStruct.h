// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "DisguiseStruct.generated.h"

USTRUCT(BlueprintType)
struct FAnimalDisguiseData
{
	GENERATED_USTRUCT_BODY()

public:
	UPROPERTY()
	TObjectPtr<USkeletalMesh> SkeletalMesh;
	UPROPERTY()
	TObjectPtr<UAnimMontage> CryMontage;
	UPROPERTY()
	TObjectPtr<UAnimMontage> EatMontage;
	UPROPERTY()
	TObjectPtr<USoundBase> CrySound;
	UPROPERTY()
	FVector SkeletalMeshLocation;
	UPROPERTY()
	float CollisionHeight;
	UPROPERTY()
	float CollisionRadius;
	UPROPERTY()
	TObjectPtr<UClass> AnimClass;
};

USTRUCT(BlueprintType)
struct FObjectDisguiseData
{
	GENERATED_USTRUCT_BODY()

public:
	UPROPERTY()
	TObjectPtr<UStaticMesh> StaticMesh;
	UPROPERTY()
	FVector StaticMeshLocation;
};
