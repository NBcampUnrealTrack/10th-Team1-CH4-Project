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

protected:
	// ANAAnimalBase를 상속한 동물만 스폰한다.
	virtual UClass* GetSpawnBaseClass() const override;

	// SkeletalMesh Bounds로 크기 박스 생성 (바닥 높이는 캡슐 아랫면 기준)
	virtual FBox GetLocalBounds(UClass* SpawnClass) const override;

	// 네비게이션 메시 위인지 확인
	virtual bool IsValidGroundLocation(const FVector& GroundLocation) const override;
};
