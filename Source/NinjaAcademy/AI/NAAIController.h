// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "NAAIController.generated.h"


UCLASS()
class NINJAACADEMY_API ANAAIController : public AAIController
{
	GENERATED_BODY()

public:
	ANAAIController(const FObjectInitializer& ObjectInitializer);

public:
	virtual void OnPossess(APawn* InPawn) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;
};
