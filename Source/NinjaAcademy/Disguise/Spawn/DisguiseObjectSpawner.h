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
	virtual bool IsValidSpawnClass(UClass* SpawnClass) override;

protected:
	// StaticMesh의 Bounds로 크기 박스 생성
	virtual FBox GetLocalBounds(UClass* SpawnClass) const override;
};
