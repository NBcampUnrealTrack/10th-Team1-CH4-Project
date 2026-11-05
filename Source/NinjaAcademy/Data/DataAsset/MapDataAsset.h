// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Struct/GameMapData.h"
#include "Engine/DataAsset.h"

#include "MapDataAsset.generated.h"

UCLASS()
class NINJAACADEMY_API UMapDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> MainMenuMap;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> LobbyMap;

	// 맵 Id를 통해 데이터 접근 가능한 Map
	UPROPERTY(EditDefaultsOnly)
	TMap<FName, FGameMapData> GameMaps;
};
