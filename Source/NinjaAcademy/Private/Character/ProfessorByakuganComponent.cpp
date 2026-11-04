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
	TArray<AActor*> Targets;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UHighlightable::StaticClass(), Targets);

	for (AActor* Actor : Targets)
	{
		IHighlightable::Execute_HighlightActor(Actor);
	}
}

void UProfessorByakuganComponent::DeactivateHighlight()
{
	TArray<AActor*> Targets;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UHighlightable::StaticClass(), Targets);
	for (AActor* Actor : Targets)
	{
		IHighlightable::Execute_UnHighlightActor(Actor);
	}
}

void UProfessorByakuganComponent::BeginPlay()
{
	Super::BeginPlay();
	
}
