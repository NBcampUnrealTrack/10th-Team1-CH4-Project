// Copyright OneBee Studios. All rights reserved.


#include "AI/NAAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Navigation/CrowdFollowingComponent.h"

// 길찾기 이동을 Detour Crowd로 한다. 동물끼리 서로의 위치/진행 방향을 보고 네비 위에서 비켜 간다.
// (RVO는 네비를 모르고 서로 밀기만 해서 좁은 곳에서 엉켜 멈춘다)
ANAAIController::ANAAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCrowdFollowingComponent>(TEXT("PathFollowingComponent")))
{
}

void ANAAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (HasAuthority() == false)
	{
		return;
	}

	// 서로 너무 붙지 않게 떨어지려는 힘도 켠다. (기본은 꺼져 있음)
	if (UCrowdFollowingComponent* CrowdComponent = Cast<UCrowdFollowingComponent>(GetPathFollowingComponent()))
	{
		CrowdComponent->SetCrowdSeparation(true);
		CrowdComponent->SetCrowdSeparationWeight(2.f);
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
