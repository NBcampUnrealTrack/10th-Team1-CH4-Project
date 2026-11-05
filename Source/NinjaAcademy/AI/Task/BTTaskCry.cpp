// Copyright OneBee Studios. All rights reserved.


#include "AI/Task/BTTaskCry.h"
#include "AI/NAAnimalBase.h"
#include "AIController.h"
#include "AI/Component/AnimalCryingComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AI/AIAnimalState.h"

UBTTaskCry::UBTTaskCry()
{
	NodeName = TEXT("Cry");
	INIT_TASK_NODE_NOTIFY_FLAGS();
	StateKey.AddEnumFilter(this, GET_MEMBER_NAME_CHECKED(UBTTaskCry, StateKey), StaticEnum<EAIAnimalState>());
}

EBTNodeResult::Type UBTTaskCry::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	ANAAnimalBase* NAAnimal = OwnerComp.GetAIOwner()->GetPawn<ANAAnimalBase>();
	if (NAAnimal == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	NAAnimal->StartCrying();

	return EBTNodeResult::InProgress;
}

void UBTTaskCry::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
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

	UAnimalCryingComponent* CryingComponent = NAAnimal->FindComponentByClass<UAnimalCryingComponent>();
	if (CryingComponent == nullptr)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (CryingComponent->IsCrying() == false)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
}

void UBTTaskCry::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);

	UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent();
	if (BBComponent == nullptr)
	{
		return;
	}

	BBComponent->SetValueAsEnum(StateKey.SelectedKeyName, static_cast<uint8>(EAIAnimalState::Choose));
}
