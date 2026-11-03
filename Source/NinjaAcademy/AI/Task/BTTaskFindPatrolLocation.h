// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTaskFindPatrolLocation.generated.h"


UCLASS()
class NINJAACADEMY_API UBTTaskFindPatrolLocation : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTaskFindPatrolLocation();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float PatrolRadius = 500.f;
};
