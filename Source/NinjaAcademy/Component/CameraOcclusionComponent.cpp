// Copyright OneBee Studios. All rights reserved.

#include "Component/CameraOcclusionComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

UCameraOcclusionComponent::UCameraOcclusionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // 로컬 컨트롤러일 때만 켠다. 안 그러면 서버에 있는 다른 플레이어의 컨트롤러에서도 틱이 돈다.
}

void UCameraOcclusionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!IsValid(PC) || !IsValid(PC->PlayerCameraManager))
	{
		return;
	}

	// 1. 시야를 가리는 컴포넌트는 TraceInterval마다 한 번만 찾고 결과를 캐시한다.
	//    플레이 중에는 내 폰, 관전 중에는 관전 대상 폰이 뷰 타깃이다.
	TraceTimer += DeltaTime;
	if (TraceTimer >= TraceInterval)
	{
		TraceTimer = 0.f;
		CachedOccluders.Reset();

		const AActor* ViewTarget = PC->GetViewTarget();
		if (IsValid(ViewTarget))
		{
			TSet<UPrimitiveComponent*> Found;
			CollectOccluders(PC->PlayerCameraManager->GetCameraLocation(), ViewTarget->GetActorLocation(), ViewTarget, Found);
			for (UPrimitiveComponent* Component : Found)
			{
				CachedOccluders.Add(Component);
			}
		}
	}

	// 2. 새로 가린 컴포넌트는 MID를 만들어 등록한다. (캐시 기준이라 매 프레임 돌아도 부담이 거의 없다)
	for (const TWeakObjectPtr<UPrimitiveComponent>& Weak : CachedOccluders)
	{
		UPrimitiveComponent* Occluder = Weak.Get();
		if (!IsValid(Occluder))
		{
			continue;
		}

		FOcclusionFadeEntry* Entry = FadeEntries.Find(Occluder);
		if (!Entry)
		{
			Entry = &FadeEntries.Add(Occluder);
			BeginFade(Occluder, *Entry);
		}
		Entry->bOccluding = true;
	}

	// 3. 알파 보간. 가리지 않게 되고 알파가 1로 돌아오면 원래 머티리얼로 복구하고 제거한다.
	for (auto It = FadeEntries.CreateIterator(); It; ++It)
	{
		UPrimitiveComponent* Component = It.Key();
		FOcclusionFadeEntry& Entry = It.Value();

		if (!IsValid(Component)) // 레벨 전환 등으로 파괴됨
		{
			It.RemoveCurrent();
			continue;
		}

		const bool bOccluding = Entry.bOccluding;
		Entry.bOccluding = false; // 다음 틱에도 캐시에 남아 있어야 다시 true가 된다.

		const float TargetAlpha = bOccluding ? FadedAlpha : 1.f;
		Entry.CurrentAlpha = FMath::FInterpConstantTo(Entry.CurrentAlpha, TargetAlpha, DeltaTime, FadeSpeed);

		if (!bOccluding && Entry.CurrentAlpha >= 1.f - KINDA_SMALL_NUMBER)
		{
			EndFade(Component, Entry);
			It.RemoveCurrent();
			continue;
		}

		ApplyAlpha(Entry);
	}
}

void UCameraOcclusionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const TPair<TObjectPtr<UPrimitiveComponent>, FOcclusionFadeEntry>& Pair : FadeEntries)
	{
		if (IsValid(Pair.Key))
		{
			EndFade(Pair.Key, Pair.Value);
		}
	}
	FadeEntries.Empty();
	CachedOccluders.Empty();

	Super::EndPlay(EndPlayReason);
}

void UCameraOcclusionComponent::CollectOccluders(const FVector& Start, const FVector& End, const AActor* ViewTarget, TSet<UPrimitiveComponent*>& OutOccluders) const
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraOcclusion), /*bTraceComplex=*/false);
	Params.AddIgnoredActor(ViewTarget);

	// 오브젝트 타입 멀티 트레이스는 첫 Block에서 멈추지 않고 사이에 낀 모든 것을 반환한다.
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(TraceRadius), Params);

	for (const FHitResult& Hit : Hits)
	{
		UPrimitiveComponent* Component = Hit.GetComponent();
		const AActor* HitActor = Hit.GetActor();
		if (!IsValid(Component) || !IsValid(HitActor))
		{
			continue;
		}

		// 변장한 학생의 DisguiseStaticMesh나 동물 AI가 페이드되면 "저건 플레이어다"라고 알려주는 꼴이 된다.
		if (HitActor->IsA<APawn>())
		{
			continue;
		}

		if (!Component->IsA<UMeshComponent>() || Component->ComponentHasTag(NoFadeTag) || HitActor->ActorHasTag(NoFadeTag))
		{
			continue;
		}

		OutOccluders.Add(Component);
	}
}

void UCameraOcclusionComponent::BeginFade(UPrimitiveComponent* Component, FOcclusionFadeEntry& Entry) const
{
	const int32 NumMaterials = Component->GetNumMaterials();
	for (int32 Index = 0; Index < NumMaterials; ++Index)
	{
		Entry.OriginalMaterials.Add(Component->GetMaterial(Index));
		Entry.DynamicMaterials.Add(Component->CreateAndSetMaterialInstanceDynamic(Index));
	}
}

void UCameraOcclusionComponent::ApplyAlpha(const FOcclusionFadeEntry& Entry) const
{
	for (UMaterialInstanceDynamic* MID : Entry.DynamicMaterials)
	{
		if (IsValid(MID))
		{
			MID->SetScalarParameterValue(FadeParameterName, Entry.CurrentAlpha);
		}
	}
}

void UCameraOcclusionComponent::EndFade(UPrimitiveComponent* Component, const FOcclusionFadeEntry& Entry) const
{
	for (int32 Index = 0; Index < Entry.OriginalMaterials.Num(); ++Index)
	{
		Component->SetMaterial(Index, Entry.OriginalMaterials[Index]);
	}
}
