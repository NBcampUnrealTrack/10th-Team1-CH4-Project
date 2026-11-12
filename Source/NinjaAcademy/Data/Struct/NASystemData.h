// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "NASystemData.generated.h"

USTRUCT(BlueprintType)
struct FNASystemData
{
	GENERATED_USTRUCT_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "System")
	int32 MinMaxPlayerCount = 2; // 최소 최대 인원 수

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "System")
	int32 MaxMaxPlayerCount = 12; // 최대 최대 인원 수

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "System")
	int32 MinTargetProfessorCount = 1; // 최소 목표 교수 수

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "System")
	int32 MinMinPassScore = 0; // 최소 합격 점수
};
