// Copyright OneBee Studios. All rights reserved.


#include "AI/Task/BTTaskHi.h"
#include "AI/NAAnimalBase.h"
#include "AIController.h"
#include "AI/Component/AnimalHiComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AI/AIAnimalState.h"

UBTTaskHi::UBTTaskHi()
{
	NodeName = TEXT("Hi");
	INIT_TASK_NODE_NOTIFY_FLAGS();
	StateKey.AddEnumFilter(this, GET_MEMBER_NAME_CHECKED(UBTTaskHi, StateKey), StaticEnum<EAIAnimalState>());
}

EBTNodeResult::Type UBTTaskHi::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	ANAAnimalBase* NAAnimal = OwnerComp.GetAIOwner()->GetPawn<ANAAnimalBase>();
	if (NAAnimal == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	NAAnimal->StartHi();

	return EBTNodeResult::InProgress;
}

void UBTTaskHi::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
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

	UAnimalHiComponent* HiComponent = NAAnimal->FindComponentByClass<UAnimalHiComponent>();
	if (HiComponent == nullptr)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (HiComponent->IsHi() == false)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
}

void UBTTaskHi::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);

	UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent();
	if (BBComponent == nullptr)
	{
		return;
	}

	BBComponent->SetValueAsEnum(StateKey.SelectedKeyName, static_cast<uint8>(EAIAnimalState::Choose));
}

