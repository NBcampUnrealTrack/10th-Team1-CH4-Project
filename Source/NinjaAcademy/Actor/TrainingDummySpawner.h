// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingDummySpawner.generated.h"

class ATrainingDummy;
class UArrowComponent;

// 자기 위치에 허수아비를 하나 세워 두고, 사라지면 잠시 뒤 다시 세움 (서버에서만 동작)
// 허수아비 하나당 스포너 하나 → 3개 세우려면 3개 배치
UCLASS()
class NINJAACADEMY_API ATrainingDummySpawner : public AActor
{
	GENERATED_BODY()

public:
	ATrainingDummySpawner();

protected:
	virtual void BeginPlay() override;

private:
	void SpawnDummy();

	UFUNCTION()
	void HandleDummyDestroyed(AActor* DestroyedActor);

protected:
	// 에디터에서 위치/방향 보기용 (게임에서는 안 보임)
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UArrowComponent> Arrow;

	// 세울 허수아비 (BP_TrainingDummy 등)
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TSubclassOf<ATrainingDummy> DummyClass;

	// 사라진 뒤 다시 생길 때까지 (이 사이 랜덤)
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0.0"))
	float MinRespawnDelay = 1.f;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0.0"))
	float MaxRespawnDelay = 3.f;

private:
	FTimerHandle RespawnTimer;
};
