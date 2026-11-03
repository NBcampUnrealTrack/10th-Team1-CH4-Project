// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTServiceRandomState.generated.h"

UCLASS()
class NINJAACADEMY_API UBTServiceRandomState : public UBTService
{
	GENERATED_BODY()

public:
	UBTServiceRandomState();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector SelectedStateKey;
};
