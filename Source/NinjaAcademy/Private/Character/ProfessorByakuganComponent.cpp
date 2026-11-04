// Copyright OneBee Studios. All rights reserved.


#include "Character/ProfessorByakuganComponent.h"

#include "NinjaAcademy.h"
#include "Character/Highlightable.h"

#include "Kismet/GameplayStatics.h"

UProfessorByakuganComponent::UProfessorByakuganComponent()
{

}

void UProfessorByakuganComponent::ActivateHighlight()
{
	HighlightedActors.Reset();
	TArray<AActor*> Targets;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UHighlightable::StaticClass(), Targets);
	HighlightedActors = Targets;

	for (AActor* Actor : HighlightedActors)
	{
		IHighlightable::Execute_HighlightActor(Actor);
	}
}

void UProfessorByakuganComponent::DeactivateHighlight()
{
	if (HighlightedActors.Num() == 0)
	{
		return;
	}

	for (AActor* Actor : HighlightedActors)
	{
		if (IsValid(Actor))
		{
			IHighlightable::Execute_UnHighlightActor(Actor);
		}
	}
	HighlightedActors.Reset();
}

void UProfessorByakuganComponent::BeginPlay()
{
	Super::BeginPlay();
	
}
