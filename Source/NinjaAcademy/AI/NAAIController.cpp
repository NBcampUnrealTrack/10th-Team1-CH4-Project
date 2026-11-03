// Copyright OneBee Studios. All rights reserved.


#include "AI/NAAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"

ANAAIController::ANAAIController()
{

}

void ANAAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (HasAuthority() == false)
	{
		return;
	}

	if (IsValid(BehaviorTreeAsset) == false)
	{
		return;
	}

	UBlackboardComponent* BBComponent = GetBlackboardComponent();

	if (UseBlackboard(BehaviorTreeAsset->BlackboardAsset, BBComponent))
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}
