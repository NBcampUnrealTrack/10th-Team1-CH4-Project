// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/GameInstanceSubsystem.h"

#include "UIEventManager.generated.h"

// 준비 버튼 클릭 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnReadyButtonClicked,
	bool // NewReadyState
);

UCLASS()
class NINJAACADEMY_API UUIEventManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	FOnReadyButtonClicked OnReadyButtonClicked;
};
