// Copyright OneBee Studios. All rights reserved.


#include "Disguise/NADisguiseObject.h"
#include "Components/StaticMeshComponent.h"
#include "NinjaAcademy.h"
#include "Engine/OverlapResult.h"

ANADisguiseObject::ANADisguiseObject()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	SetRootComponent(StaticMesh);
	StaticMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	StaticMesh->SetCollisionObjectType(ECollisionChannel::ECC_WorldStatic);
	StaticMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
}

void ANADisguiseObject::BeginPlay()
{
	Super::BeginPlay();
	
}

bool ANADisguiseObject::CanDisguise_Implementation(AActor* Player, FVector& OutLocation, FRotator& OutRotation) const
{
	if (Player == nullptr || StaticMesh->GetStaticMesh() == nullptr)
	{
		return false;
	}

	// 메시를 감싸는 상자 (레벨에 놓인 이 물체는 크기를 바꿨을 수 있어서 메시 원본 크기로), 플레이어 방향 그대로
	const FBox MeshBox = StaticMesh->GetStaticMesh()->GetBoundingBox();
	return FindFreeLocation(Player, MeshBox, FQuat::Identity, OutLocation, OutRotation);
}

UDisguiseDataAsset* ANADisguiseObject::GetDisguiseDataAsset_Implementation() const
{
	return DisguiseDataAsset;
}

void ANADisguiseObject::HighlightActor()
{
	StaticMesh->SetRenderCustomDepth(true);
	StaticMesh->SetCustomDepthStencilValue(CUSTOM_STENCIL_HIGHLIGHT);
}

void ANADisguiseObject::UnHighlightActor()
{
	StaticMesh->SetRenderCustomDepth(false);
}

