// Copyright OneBee Studios. All rights reserved.


#include "Character/ProfessorByakuganComponent.h"

#include "NinjaAcademy.h"
#include "Character/Highlightable.h"
#include "Character/ProfessorCharacter.h"
#include "Core/NAPlayerController.h"

#include "Kismet/GameplayStatics.h"

UProfessorByakuganComponent::UProfessorByakuganComponent()
{

}

void UProfessorByakuganComponent::ActivateHighlight()
{
	if (OwnerController->IsLocalController() == false)
	{
		return;
	}
	HighlightedActors.Reset();

	ULocalPlayer* LP = OwnerController->GetLocalPlayer();
	if (!LP || !LP->ViewportClient || !LP->ViewportClient->Viewport)
	{
		return;
	}

	FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(
		LP->ViewportClient->Viewport,
		GetWorld()->Scene,
		LP->ViewportClient->EngineShowFlags).SetRealtimeUpdate(true));

	FVector ViewLocation;
	FRotator ViewRotation;
	FSceneView* View = LP->CalcSceneView(&ViewFamily, ViewLocation, ViewRotation, LP->ViewportClient->Viewport);
	if (!View)
	{
		return;
	}

	TArray<AActor*> Candidates;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UHighlightable::StaticClass(), Candidates);

	for (AActor* Candidate : Candidates)
	{
		if (Candidate->GetClass()->ImplementsInterface(UHighlightable::StaticClass()) == false)
		{
			continue;
		}

		const FBox Box = Candidate->GetComponentsBoundingBox();
		if (!Box.IsValid)
		{
			continue;
		}

		if (View->ViewFrustum.IntersectBox(Box.GetCenter(), Box.GetExtent()))
		{
			IHighlightable::Execute_HighlightActor(Candidate);
			HighlightedActors.Add(Candidate);
		}
	}
}

void UProfessorByakuganComponent::DeactivateHighlight()
{
	if (HighlightedActors.Num() == 0)
	{
		return;
	}

	for (const TWeakObjectPtr<AActor>& Target : HighlightedActors)
	{
		if (Target.IsValid() == false)
		{
			continue;
		}

		if (AActor* Actor = Target.Get())
		{
			IHighlightable::Execute_UnHighlightActor(Actor);
		}
	}
	HighlightedActors.Reset();
}

void UProfessorByakuganComponent::BeginPlay()
{
	Super::BeginPlay();

	ProfessorCharacter = CastChecked<AProfessorCharacter>(GetOwner());
	OwnerController = ProfessorCharacter ? CastChecked<ANAPlayerController>(ProfessorCharacter->GetController()) : nullptr;
}
