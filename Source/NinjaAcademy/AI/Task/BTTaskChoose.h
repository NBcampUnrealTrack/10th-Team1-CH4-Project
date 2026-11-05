// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTaskChoose.generated.h"

/**
 * 
 */
UCLASS()
class NINJAACADEMY_API UBTTaskChoose : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTaskChoose();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector StateKey;
};
