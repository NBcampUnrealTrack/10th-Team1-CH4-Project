// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Disguise/Spawn/DisguiseSpawnerBase.h"
#include "DisguiseAnimalSpawner.generated.h"

UCLASS()
class NINJAACADEMY_API ADisguiseAnimalSpawner : public ADisguiseSpawnerBase
{
	GENERATED_BODY()

public:
	ADisguiseAnimalSpawner();

public:
	virtual FTransform FindRandomTransform() override;
	virtual bool IsValidSpawnClass(UClass* SpawnClass) override;

protected:
	UPROPERTY(EditAnywhere, Category = "AnimalSpawner")
	float SpawnMinDistance = 100.0f;
};
