// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/GameInstanceSubsystem.h"

#include "DisguiseManager.generated.h"

UCLASS()
class NINJAACADEMY_API UDisguiseManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void Disguise(APlayerController* PlayerController, AActor* TargetActor);
	void Undisguise(APlayerController* PlayerController);
};
