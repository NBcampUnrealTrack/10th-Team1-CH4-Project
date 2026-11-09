// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Disguise/Spawn/DisguiseSpawnerBase.h"
#include "DisguiseObjectSpawner.generated.h"

UCLASS()
class NINJAACADEMY_API ADisguiseObjectSpawner : public ADisguiseSpawnerBase
{
	GENERATED_BODY()

public:
	ADisguiseObjectSpawner();

public:
	virtual FTransform FindRandomTransform() override;
	virtual bool IsValidSpawnClass(UClass* SpawnClass) override;
};
