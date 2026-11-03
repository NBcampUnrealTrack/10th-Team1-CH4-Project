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
	bNotifyTick = true;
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

	UAnimMontage* CryMontage = CryingComponent->GetMontage();

	if (CryMontage == nullptr)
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

	bool bStopped = AnimInstance->Montage_GetIsStopped(CryMontage);
	if (bStopped)
	{
		BBComponent->SetValueAsEnum(TEXT("AIAnimalState"), (uint8)EAIAnimalState::Idle);
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
}
