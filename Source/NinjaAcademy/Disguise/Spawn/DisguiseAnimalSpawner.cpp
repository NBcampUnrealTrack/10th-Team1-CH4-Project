// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Spawn/DisguiseAnimalSpawner.h"
#include "AI/NAAnimalBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "NavigationSystem.h"

ADisguiseAnimalSpawner::ADisguiseAnimalSpawner()
{

}

bool ADisguiseAnimalSpawner::IsValidSpawnClass(UClass* SpawnClass)
{
	return SpawnClass != nullptr && SpawnClass->IsChildOf(ANAAnimalBase::StaticClass());
}

FBox ADisguiseAnimalSpawner::GetLocalBounds(UClass* SpawnClass) const
{
	// BP에서 지정한 Mesh/캡슐 값은 클래스 기본 객체(CDO)에 들어 있음
	const ANAAnimalBase* DefaultAnimal = SpawnClass->GetDefaultObject<ANAAnimalBase>();
	if (DefaultAnimal == nullptr)
	{
		return FBox(ForceInit);
	}

	const USkeletalMeshComponent* MeshComponent = DefaultAnimal->GetMesh();
	const UCapsuleComponent* Capsule = DefaultAnimal->GetCapsuleComponent();
	if (MeshComponent == nullptr || Capsule == nullptr || MeshComponent->GetSkeletalMeshAsset() == nullptr)
	{
		return FBox(ForceInit);
	}

	// 1. SkeletalMesh 에셋의 Bounds (메시 원점 기준, 회전/스케일 미적용 상태)
	const FBox MeshBox = MeshComponent->GetSkeletalMeshAsset()->GetBounds().GetBox();

	// 2. 메시 컴포넌트의 상대 위치/회전/스케일 적용 -> 액터 피벗(캡슐 중심) 기준 박스
	//    (보통 메시는 Z -HalfHeight, Yaw -90 으로 붙어 있음)
	FBox Box = MeshBox.TransformBy(MeshComponent->GetRelativeTransform());

	// 3. 실제로 바닥을 밟는 건 캡슐이므로 바닥 높이는 캡슐 아랫면 기준
	//    CDO는 월드에 없어서 GetScaledCapsuleHalfHeight()가 BP Scale을 반영 못 하므로 직접 곱함
	//    (엔진도 캡슐 Scale은 X/Y/Z 중 가장 작은 값을 사용)
	const float CapsuleHalfHeight = Capsule->GetUnscaledCapsuleHalfHeight() * Capsule->GetRelativeScale3D().GetAbsMin();
	Box.Min.Z = -CapsuleHalfHeight;
	Box.Max.Z = FMath::Max(Box.Max.Z, Box.Min.Z + 1.f);

	return Box;
}

bool ADisguiseAnimalSpawner::IsValidGroundLocation(const FVector& GroundLocation) const
{
	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (NavSystem == nullptr)
	{
		return false;
	}

	// 바닥 지점 근처에 네비게이션이 있는지 확인
	FNavLocation NavLocation;
	return NavSystem->ProjectPointToNavigation(GroundLocation, NavLocation, FVector(10.f, 10.f, 50.f));
}
