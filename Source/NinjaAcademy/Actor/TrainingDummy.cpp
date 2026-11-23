// Copyright OneBee Studios. All rights reserved.

#include "Actor/TrainingDummy.h"

#include "Components/StaticMeshComponent.h"
#include "Core/NACollision.h"

ATrainingDummy::ATrainingDummy()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true; // 서버에서 생성/파괴하면 클라이언트에도 생기고 사라짐

	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	SetRootComponent(StaticMesh);
	StaticMesh->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.3f));

	// 플레이어는 못 지나가고, 교수 공격(ECC_ProfessorAttack 라인/구 판정)에 맞음, 카메라는 통과
	StaticMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	StaticMesh->SetCollisionObjectType(ECC_WorldDynamic);
	StaticMesh->SetCollisionResponseToAllChannels(ECR_Block);
	StaticMesh->SetCollisionResponseToChannel(ECC_ProfessorAttack, ECR_Block);
	StaticMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ATrainingDummy::OnHitByShuriken()
{
	if (HasAuthority() == false)
	{
		return;
	}

	Destroy();
}
