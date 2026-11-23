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

protected:
	// 변신 오브젝트(ANADisguiseObject)만 스폰한다.
	virtual UClass* GetSpawnBaseClass() const override;

	// StaticMesh의 Bounds로 크기 박스 생성
	virtual FBox GetLocalBounds(UClass* SpawnClass) const override;
};
