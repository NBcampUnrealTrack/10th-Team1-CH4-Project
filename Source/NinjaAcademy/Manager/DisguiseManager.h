// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/GameInstanceSubsystem.h"

#include "DisguiseManager.generated.h"

class ANAPlayerController;
class USkeletalMesh;
class UAnimInstance;

UCLASS()
class NINJAACADEMY_API UDisguiseManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void Disguise(ANAPlayerController* NAPlayerController, AActor* TargetActor);
	void Disguise(ANAPlayerController* NAPlayerController, USkeletalMesh* SkeletalMesh, TSubclassOf<UAnimInstance> AnimClass);
	void Undisguise(ANAPlayerController* NAPlayerController);
};
