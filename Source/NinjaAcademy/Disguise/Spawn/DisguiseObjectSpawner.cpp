// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Spawn/DisguiseObjectSpawner.h"
#include "Components/StaticMeshComponent.h"
#include "Disguise/NADisguiseObject.h"
#include "Engine/StaticMesh.h"

ADisguiseObjectSpawner::ADisguiseObjectSpawner()
{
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
