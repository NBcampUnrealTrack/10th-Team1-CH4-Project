// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GraphicsQuality.h"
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

// 플레이어 환경 설정 (설정 메뉴). 기본값은 세이브가 없는 첫 실행 때 사용된다.
USTRUCT()
struct FSettingsData
{
	GENERATED_BODY()

	// 전역 볼륨 (0 ~ 1)
	UPROPERTY(SaveGame)
	float MasterVolume = 1.f;

	// 마우스 감도 배율 (X, Y 공통)
	UPROPERTY(SaveGame)
	float MouseSensitivity = 1.f;

	// 전반적인 그래픽 퀄리티
	UPROPERTY(SaveGame)
	EGraphicsQuality GraphicsQuality = EGraphicsQuality::High;
};

UCLASS()
class NINJAACADEMY_API UNASaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/* Player */
	UPROPERTY(SaveGame)
	FPlayerData PlayerData;

	/* Settings */
	UPROPERTY(SaveGame)
	FSettingsData SettingsData;
};
