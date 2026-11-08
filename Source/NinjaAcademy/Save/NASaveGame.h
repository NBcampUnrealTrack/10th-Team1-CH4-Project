// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/SaveGame.h"

#include "NASaveGame.generated.h"

USTRUCT()
struct FPlayerData
{
	GENERATED_BODY()

	// 닉네임
	UPROPERTY(SaveGame)
	FString Nickname;
};

UCLASS()
class NINJAACADEMY_API UNASaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/* Player */
	UPROPERTY(SaveGame)
	FPlayerData PlayerData;
};
