// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/GameInstanceSubsystem.h"

#include "UIEventManager.generated.h"

// 플레이어 Ready 상태 변경 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnPlayerReadyStateUpdated,
	bool // NewReadyState
);

UCLASS()
class NINJAACADEMY_API UUIEventManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	FOnPlayerReadyStateUpdated OnPlayerReadyStateUpdated;
};
