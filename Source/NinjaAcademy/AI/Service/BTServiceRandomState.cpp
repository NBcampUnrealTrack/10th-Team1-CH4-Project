// Copyright OneBee Studios. All rights reserved.


#include "AI/Service/BTServiceRandomState.h"
#include "AIController.h"
#include "AI/NAAnimalBase.h"
#include "AI/AIAnimalState.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTServiceRandomState::UBTServiceRandomState()
{
	NodeName = TEXT("Random State");
	Interval = 3.0f;
	RandomDeviation = 0.5f;
}

void UBTServiceRandomState::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController == nullptr)
	{
		return;
	}

	ANAAnimalBase* NAAnimal = AIController->GetPawn<ANAAnimalBase>();
	if (NAAnimal == nullptr)
	{
		return;
	}

	UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent();
	if (BBComponent == nullptr)
	{
		return;
	}

	EAIAnimalState CurrentState = (EAIAnimalState)BBComponent->GetValueAsEnum(SelectedStateKey.SelectedKeyName);
	if (CurrentState == EAIAnimalState::Cry || CurrentState == EAIAnimalState::Eat)
	{
		return;
	}

	float RandValue = FMath::FRandRange(0.0f, 100.0f);
	EAIAnimalState NextState = EAIAnimalState::Idle;

	if (RandValue <= 30.0f)
	{
		NextState = FMath::RandBool() ? EAIAnimalState::Cry : EAIAnimalState::Eat;
	}
	else
	{
		NextState = FMath::RandBool() ? EAIAnimalState::Idle : EAIAnimalState::Patrol;
	}

	BBComponent->SetValueAsEnum(SelectedStateKey.SelectedKeyName, (uint8)NextState);
}
