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
	bNotifyTick = true;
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

	UAnimMontage* EatMontage = EatingComponent->GetMontage();

	if (EatMontage == nullptr)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent();
	if (BBComponent == nullptr)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (bool bStopped = AnimInstance->Montage_GetIsStopped(EatMontage))
	{
		BBComponent->SetValueAsEnum(TEXT("AIAnimalState"), (uint8)EAIAnimalState::Idle);
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
}

