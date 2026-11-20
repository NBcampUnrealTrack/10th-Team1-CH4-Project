// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Spawn/DisguiseObjectSpawner.h"
#include "Components/StaticMeshComponent.h"
#include "Disguise/NADisguiseObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

ADisguiseObjectSpawner::ADisguiseObjectSpawner()
{
}

void ADisguiseObjectSpawner::SpawnDisguiseActor()
{
	if (ObjectLayouts.IsEmpty())
	{
		Super::SpawnDisguiseActor();
		return;
	}

	if (!HasAuthority() || !LayoutObjectClass)
	{
		return;
	}

	const FBox LocalBounds = GetLocalBounds(LayoutObjectClass);
	if (!LocalBounds.IsValid)
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] Layout object has no mesh bounds"), *GetName());
		return;
	}

	TArray<TArray<FTransform>> ValidLayouts;
	for (const FDisguiseObjectSpawnLayout& Layout : ObjectLayouts)
	{
		TArray<FTransform> WorldTransforms;
		TArray<FBox> WorldBounds;
		for (const FTransform& LocalTransform : Layout.LocalTransforms)
		{
			const FTransform Candidate = LocalTransform * GetActorTransform();
			const FBox Bounds = LocalBounds.TransformBy(Candidate);
			if (IsOverlappingWorld(LocalBounds, Candidate) ||
				WorldBounds.ContainsByPredicate([&Bounds](const FBox& Other) { return Bounds.Intersect(Other); }))
			{
				break;
			}

			WorldTransforms.Add(Candidate);
			WorldBounds.Add(Bounds);
		}

		if (!WorldTransforms.IsEmpty() && WorldTransforms.Num() == Layout.LocalTransforms.Num())
		{
			ValidLayouts.Add(MoveTemp(WorldTransforms));
		}
	}

	if (ValidLayouts.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] All object layouts are empty or blocked"), *GetName());
		return;
	}

	const TArray<FTransform>& ChosenLayout = ValidLayouts[FMath::RandHelper(ValidLayouts.Num())];
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TArray<ANADisguiseObject*> SpawnedObjects;
	for (const FTransform& Transform : ChosenLayout)
	{
		ANADisguiseObject* Object = GetWorld()->SpawnActor<ANADisguiseObject>(LayoutObjectClass, Transform, SpawnParams);
		if (!Object)
		{
			for (ANADisguiseObject* SpawnedObject : SpawnedObjects)
			{
				SpawnedObject->Destroy();
			}
			UE_LOG(LogTemp, Warning, TEXT("[%s] Could not spawn the full object layout"), *GetName());
			return;
		}
		SpawnedObjects.Add(Object);
	}
}

bool ADisguiseObjectSpawner::IsValidSpawnClass(UClass* SpawnClass)
{
	return SpawnClass != nullptr && SpawnClass->IsChildOf(ANADisguiseObject::StaticClass());
}

FBox ADisguiseObjectSpawner::GetLocalBounds(UClass* SpawnClass) const
{
	// BP에서 지정한 Mesh는 클래스 기본 객체(CDO)에 들어 있음
	const ANADisguiseObject* DefaultObject = SpawnClass->GetDefaultObject<ANADisguiseObject>();
	const UStaticMeshComponent* MeshComponent = DefaultObject ? DefaultObject->GetStaticMeshComponent() : nullptr;

	if (MeshComponent == nullptr || MeshComponent->GetStaticMesh() == nullptr)
	{
		return FBox(ForceInit);
	}

	// 1. StaticMesh 에셋의 Bounds (메시 원점 기준, 스케일 미적용 상태)
	const FBox MeshBox = MeshComponent->GetStaticMesh()->GetBounds().GetBox();

	// 2. BP에서 설정한 Scale 적용
	return MeshBox.TransformBy(FTransform(FQuat::Identity, FVector::ZeroVector, MeshComponent->GetRelativeScale3D()));
}
