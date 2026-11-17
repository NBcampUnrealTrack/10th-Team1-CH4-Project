// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorByakuganComponent.h"

#include "NinjaAcademy.h"

#include "Character/ProfessorCharacter.h"
#include "Character/XRay.h"
#include "Core/NAGameState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/NAPlayerController.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

UProfessorByakuganComponent::UProfessorByakuganComponent()
{
	SetIsReplicatedByDefault(true);
}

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

	// 오너와 컨트롤러는 캐싱하지 않고 사용할 때마다 얻는다. 빙의 전이거나 다른 머신의 캐릭터면 컨트롤러가 없을 수 있다.
	const AProfessorCharacter* ProfessorCharacter = GetOwner<AProfessorCharacter>();
	const ANAPlayerController* OwnerController = IsValid(ProfessorCharacter) ? ProfessorCharacter->GetController<ANAPlayerController>() : nullptr;
	if (!IsValid(OwnerController) || OwnerController->IsLocalController() == false)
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

void UProfessorByakuganComponent::SpawnXRayEffect() const
{
	const ACharacter* Owner = GetOwner<ACharacter>();
	if (!IsValid(Owner) || !IsValid(XRayBlurEffect))
	{
		return;
	}

	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (IsValid(Mesh) && Mesh->DoesSocketExist(XRayEffectAttachName))
	{
		// 눈 쪽 본/소켓에 붙여서, 이펙트가 재생되는 동안 머리를 따라다니게 한다.
		UNiagaraFunctionLibrary::SpawnSystemAttached(
			XRayBlurEffect, Mesh, XRayEffectAttachName, XRayEffectOffset, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
	}
	else
	{
		// 붙일 본/소켓이 없으면 교수 위치에서 재생한다.
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, XRayBlurEffect, Owner->GetActorLocation(), Owner->GetActorRotation());
	}
}

void UProfessorByakuganComponent::ServerPlayXRayEffect_Implementation()
{
	MulticastPlayXRayEffect();
}

void UProfessorByakuganComponent::MulticastPlayXRayEffect_Implementation()
{
	// 스킬을 쓴 플레이어는 ActivateByakuganSkill에서 이미 재생했다.
	const ACharacter* Owner = GetOwner<ACharacter>();
	if (!IsValid(Owner) || Owner->IsLocallyControlled())
	{
		return;
	}

	SpawnXRayEffect();
}

void UProfessorByakuganComponent::ActivateByakuganSkill()
{
	// 스킬 입력은 로컬 플레이어에게서만 들어온다.
	// 스킬을 쓴 플레이어는 서버 응답을 기다리지 않고 바로 이펙트를 재생하고, 다른 플레이어에게는 서버를 거쳐 알린다.
	SpawnXRayEffect();

	if (const AActor* Owner = GetOwner())
	{
		if (Owner->HasAuthority())
		{
			MulticastPlayXRayEffect();
		}
		else
		{
			ServerPlayXRayEffect();
		}
	}

	// 사운드는 스킬을 쓴 플레이어에게만 들린다.
	if (IsValid(XRayCastSound))
	{
		UGameplayStatics::PlaySound2D(this, XRayCastSound);
	}

	ActivateActorXRay();

	FTimerHandle ByakuganDurationTimer;
	GetWorld()->GetTimerManager().SetTimer(ByakuganDurationTimer, this, &UProfessorByakuganComponent::DeactivateActorXRay, 1.0f, false);
}
