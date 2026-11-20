// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Disguise/Spawn/DisguiseSpawnerBase.h"
#include "DisguiseObjectSpawner.generated.h"

class ANADisguiseObject;

USTRUCT()
struct FDisguiseObjectSpawnLayout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Layout")
	TArray<FTransform> LocalTransforms;
};

UCLASS()
class NINJAACADEMY_API ADisguiseObjectSpawner : public ADisguiseSpawnerBase
{
	GENERATED_BODY()

public:
	ADisguiseObjectSpawner();

public:
	bool HasObjectLayouts() const { return !ObjectLayouts.IsEmpty(); }
	virtual void SpawnDisguiseActor() override;
	virtual bool IsValidSpawnClass(UClass* SpawnClass) override;

protected:
	// StaticMesh의 Bounds로 크기 박스 생성
	virtual FBox GetLocalBounds(UClass* SpawnClass) const override;

private:
	UPROPERTY(EditInstanceOnly, Category = "Layout")
	TSubclassOf<ANADisguiseObject> LayoutObjectClass;

	// 하나의 배치안에 속한 물체는 함께 스폰한다. 비워두면 기존 스폰 테이블을 사용한다.
	UPROPERTY(EditInstanceOnly, Category = "Layout")
	TArray<FDisguiseObjectSpawnLayout> ObjectLayouts;
};
