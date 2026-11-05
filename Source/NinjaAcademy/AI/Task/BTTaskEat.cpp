// Copyright OneBee Studios. All rights reserved.


#include "AI/Task/BTTaskEat.h"
#include "AI/NAAnimalBase.h"
#include "AIController.h"
#include "AI/Component/AnimalEatingComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AI/AIAnimalState.h"

UBTTaskEat::UBTTaskEat()
{
	NodeName = TEXT("Eat");
	INIT_TASK_NODE_NOTIFY_FLAGS();
	StateKey.AddEnumFilter(this, GET_MEMBER_NAME_CHECKED(UBTTaskEat, StateKey), StaticEnum<EAIAnimalState>());
}

EBTNodeResult::Type UBTTaskEat::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	ANAAnimalBase* NAAnimal = OwnerComp.GetAIOwner()->GetPawn<ANAAnimalBase>();
	if (NAAnimal == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	NAAnimal->StartEating();

	return EBTNodeResult::InProgress;
}

void UBTTaskEat::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	ANAAnimalBase* NAAnimal = OwnerComp.GetAIOwner()->GetPawn<ANAAnimalBase>();
	if (NAAnimal == nullptr)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	UAnimInstance* AnimInstance = NAAnimal->GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	UAnimalEatingComponent* EatingComponent = NAAnimal->FindComponentByClass<UAnimalEatingComponent>();
	if (EatingComponent == nullptr)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (EatingComponent->IsEating() == false)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
}

void UBTTaskEat::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);

	UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent();
	if (BBComponent == nullptr)
	{
		return;
	}

	BBComponent->SetValueAsEnum(StateKey.SelectedKeyName, static_cast<uint8>(EAIAnimalState::Choose));
}

