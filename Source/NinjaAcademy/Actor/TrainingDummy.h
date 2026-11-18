// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingDummy.generated.h"

// 로비 수리검 연습용 허수아비: 교수 공격에 맞으면 사라짐 (다시 생기는 건 ATrainingDummySpawner가 처리)
UCLASS()
class NINJAACADEMY_API ATrainingDummy : public AActor
{
	GENERATED_BODY()

public:
	ATrainingDummy();

	// 교수 공격에 맞았을 때 (서버에서 불림)
	void OnHitByShuriken();

protected:
	// 메시는 BP에서 지정 (메시에 Simple Collision이 있어야 공격에 맞음)
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> StaticMesh;
};
