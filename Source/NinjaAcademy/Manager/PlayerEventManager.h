// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/LocalPlayerSubsystem.h"

#include "PlayerEventManager.generated.h"

UCLASS()
class NINJAACADEMY_API UPlayerEventManager : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	// 이 액터를 조종하는 로컬 플레이어의 허브
	// 원격 플레이어 또는 AI면 nullptr 반환
	static UPlayerEventManager* Get(const AActor* Context);
};
