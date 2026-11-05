// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Struct/GameMapData.h"
#include "Engine/DataAsset.h"

#include "MapDataAsset.generated.h"

enum class EGameMapType : uint8;

UCLASS()
class NINJAACADEMY_API UMapDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> MainMenuMap;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> LobbyMap;

	// EGameMapType을 key로 하여 맵의 데이터를 관리하는 Map
	UPROPERTY(EditDefaultsOnly)
	TMap<EGameMapType, FGameMapData> GameMaps;
};
