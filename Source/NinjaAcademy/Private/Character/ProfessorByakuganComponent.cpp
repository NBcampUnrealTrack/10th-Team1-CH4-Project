// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorByakuganComponent.h"

#include "NinjaAcademy.h"

#include "Character/ProfessorCharacter.h"
#include "Character/XRay.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Kismet/GameplayStatics.h"

UProfessorByakuganComponent::UProfessorByakuganComponent()
{
}

// TODO: GetController로 사용하는 부분을 캐싱된 OwnerController로 변경. 현재는 BeginPlay()에서 크래시 남.
void UProfessorByakuganComponent::ActivateActorXRay()
{
	/**
	 * 정상적인 스킬 사용 상황에서는 DeactivateActorXRay()를 호출할 필요가 없음.
	 * debug/dev 빌드에서 사용하는 백안 On/Off 기능을 위해 DeactivateActorXRay()를 호출.
	 */
#if (UE_BUILD_DEBUG || UE_BUILD_DEVELOPMENT)
	DeactivateActorXRay();
#endif

	if (!IsValid(GetWorld()))
	{
		return;
	}

	ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return;
	}

	if (NAGameState->GetGamePhase() == EGamePhase::Preparation)
	{
		return;
	}

	if (ProfessorCharacter->GetController()->IsLocalController() == false)
	{
		return;
	}
	HighlightedActors.Reset();

	ULocalPlayer* LP = Cast<ANAPlayerController>(ProfessorCharacter->GetController())->GetLocalPlayer();
	if (!LP || !LP->ViewportClient || !LP->ViewportClient->Viewport)
	{
		return;
	}

	FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(
										   LP->ViewportClient->Viewport,
										   GetWorld()->Scene,
										   LP->ViewportClient->EngineShowFlags)
										   .SetRealtimeUpdate(true));

	FVector ViewLocation;
	FRotator ViewRotation;
	FSceneView* View = LP->CalcSceneView(&ViewFamily, ViewLocation, ViewRotation, LP->ViewportClient->Viewport);
	if (!View)
	{
		return;
	}

	TArray<AActor*> Candidates;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UXRay::StaticClass(), Candidates);

	for (AActor* Candidate : Candidates)
	{
		// 혹시 모르니 자기 자신은 제외
		if (Candidate == ProfessorCharacter)
		{
			continue;
		}

		IXRay* Target = Cast<IXRay>(Candidate);
		if (!Target)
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
			Target->ActivateXRay();
			HighlightedActors.Add(Candidate);
		}
	}
}

void UProfessorByakuganComponent::DeactivateActorXRay()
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
			IXRay* XRayActor = Cast<IXRay>(Actor);
			XRayActor->DeactivateXRay();
		}
	}
	HighlightedActors.Reset();
}

void UProfessorByakuganComponent::ActivateByakuganSkill()
{
	ActivateActorXRay();

	FTimerHandle ByakuganDurationTimer;
	GetWorld()->GetTimerManager().SetTimer(ByakuganDurationTimer, this, &UProfessorByakuganComponent::DeactivateActorXRay, 1.0f, false);
}

void UProfessorByakuganComponent::BeginPlay()
{
	Super::BeginPlay();

	ProfessorCharacter = CastChecked<AProfessorCharacter>(GetOwner());
	// OwnerController = ProfessorCharacter ? CastChecked<ANAPlayerController>(ProfessorCharacter->GetController()) : nullptr;
}
