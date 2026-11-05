// Copyright OneBee Studios. All rights reserved.


#include "AI/Task/BTTaskChoose.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AI/AIAnimalState.h"

UBTTaskChoose::UBTTaskChoose()
{
	NodeName = TEXT("Choose");
	StateKey.AddEnumFilter(this, GET_MEMBER_NAME_CHECKED(UBTTaskChoose, StateKey), StaticEnum<EAIAnimalState>());
}

EBTNodeResult::Type UBTTaskChoose::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent();

	if (BBComponent == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	BBComponent->SetValueAsEnum(StateKey.SelectedKeyName, static_cast<uint8>(EAIAnimalState::Choose));
	UE_LOG(LogTemp, Error, TEXT("SelectedKeyName : %s"), *StateKey.SelectedKeyName.ToString());
	return EBTNodeResult::Succeeded;
}
