// Copyright OneBee Studios. All rights reserved.


#include "AI/Task/BTTaskFindPatrolLocation.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTaskFindPatrolLocation::UBTTaskFindPatrolLocation()
{
	NodeName = TEXT("Find Patorl sLocation");
}

EBTNodeResult::Type UBTTaskFindPatrolLocation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	UNavigationSystemV1* NaviSystem = UNavigationSystemV1::GetNavigationSystem(GetWorld());
	if (NaviSystem == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	FVector Origin = AIController->GetPawn()->GetActorLocation();
	FNavLocation RandomLocation;

	// 지금 자리에서 실제로 걸어갈 수 있는 지점만 고른다. (벽 너머 끊긴 네비 조각을 고르면 길이 없어 제자리에 머문다)
	if (NaviSystem->GetRandomReachablePointInRadius(Origin, PatrolRadius, RandomLocation))
	{
		OwnerComp.GetBlackboardComponent()->SetValueAsVector(TEXT("PatrolLocation"), RandomLocation.Location);
		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
