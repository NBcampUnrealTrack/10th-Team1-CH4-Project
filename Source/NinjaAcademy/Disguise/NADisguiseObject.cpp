// Copyright OneBee Studios. All rights reserved.


#include "Disguise/NADisguiseObject.h"
#include "Components/StaticMeshComponent.h"
#include "Disguise/DataAsset/DisguiseObjectDataAsset.h"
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
	const UStaticMesh* PropMesh = StaticMesh->GetStaticMesh();
	if (Player == nullptr || PropMesh == nullptr)
	{
		return false;
	}

	// 배치된 소품과 학생의 변신용 메시가 다를 수 있으므로 변신용 메시의 크기로 검사한다.
	const UDisguiseObjectDataAsset* ObjectData = Cast<UDisguiseObjectDataAsset>(DisguiseDataAsset);
	const UStaticMesh* DisguiseMesh = ObjectData && ObjectData->Mesh ? ObjectData->Mesh.Get() : PropMesh;
	const FBox MeshBox = DisguiseMesh->GetBoundingBox();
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

