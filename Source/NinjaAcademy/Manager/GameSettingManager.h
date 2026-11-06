// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GameMapType.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GameSettingManager.generated.h"

UCLASS()
class NINJAACADEMY_API UGameSettingManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 최대 인원 수
	int32 MaxPlayerCount = 5;

	// 목표 교수 수
	int32 TargetProfessorCount = 1;

	// 게임 준비 시간
	float PreparationDuration = 30.f;

	// 게임 진행 시간
	float GameDuration = 300.f;

	// 게임 맵 종류
	EGameMapType GameMapType = EGameMapType::None;
};
