// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GameMapType.h"

#include "GameMapData.generated.h"

USTRUCT()
struct FGameMapData
{
	GENERATED_BODY()

public:
	// 맵 종류
	UPROPERTY(EditDefaultsOnly)
	EGameMapType GameMapType = EGameMapType::None;

	// 맵 이름
	UPROPERTY(EditDefaultsOnly)
	FText MapName;

	// 맵 설명
	UPROPERTY(EditDefaultsOnly)
	FText Description;

	// 맵 에셋
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> Map;

	// 맵 미리보기 이미지
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UTexture2D> Thumbnail;
};
