// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "DisguiseStruct.generated.h"

class UDisguiseDataAsset;

USTRUCT(BlueprintType)
struct FAnimalDisguiseData
{
	GENERATED_USTRUCT_BODY()

public:
	UPROPERTY()
	TObjectPtr<USkeletalMesh> SkeletalMesh;
	UPROPERTY()
	TObjectPtr<UClass> AnimClass;
	UPROPERTY()
	TObjectPtr<UAnimMontage> CryMontage;
	UPROPERTY()
	TObjectPtr<UAnimMontage> HiMontage;
	UPROPERTY()
	TObjectPtr<USoundBase> CrySound;
	UPROPERTY()
	FVector SkeletalMeshLocation;
	UPROPERTY()
	float CollisionHeight;
	UPROPERTY()
	float CollisionRadius;
};

USTRUCT(BlueprintType)
struct FObjectDisguiseData
{
	GENERATED_USTRUCT_BODY()

public:
	UPROPERTY()
	TObjectPtr<UStaticMesh> StaticMesh;
	UPROPERTY()
	float StaticMeshHeight;
};

USTRUCT()
struct FDisguiseFailurePartState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UDisguiseDataAsset> DataAsset;

	UPROPERTY()
	double EndServerTime = 0.0;
};

// 변신 대상별로 획득한 변신 점수. 서버가 기록하고 해당 학생에게만 복제된다. (ANAPlayerState::DisguisePoints)
USTRUCT(BlueprintType)
struct FDisguisePointEntry
{
	GENERATED_USTRUCT_BODY()

public:
	// 변신 대상 ID (UDisguiseDataAsset::DisguiseID)
	UPROPERTY()
	FName DisguiseID;

	// 이 대상으로 획득한 최고 점수
	UPROPERTY()
	int32 Point = 0;
};
