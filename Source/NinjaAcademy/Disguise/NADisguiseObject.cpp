// Copyright OneBee Studios. All rights reserved.


#include "Disguise/NADisguiseObject.h"
#include "Components/StaticMeshComponent.h"
#include "NinjaAcademy.h"

ANADisguiseObject::ANADisguiseObject()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	SetRootComponent(StaticMesh);

	StaticMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	StaticMesh->SetCollisionObjectType(ECollisionChannel::ECC_PhysicsBody);
	StaticMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	StaticMesh->SetSimulatePhysics(true);
	StaticMesh->SetEnableGravity(true);
}

void ANADisguiseObject::BeginPlay()
{
	Super::BeginPlay();
	
}

bool ANADisguiseObject::CanDisguise_Implementation() const
{
	return true;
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

