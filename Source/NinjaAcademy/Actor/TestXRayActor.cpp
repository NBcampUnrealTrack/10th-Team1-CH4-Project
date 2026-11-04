// Copyright OneBee Studios. All rights reserved.


#include "Actor/TestXRayActor.h"

#include "NinjaAcademy.h"

ATestXRayActor::ATestXRayActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	SetRootComponent(RootSceneComponent);
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(RootSceneComponent);
}

void ATestXRayActor::ActivateXRay()
{
	MeshComponent->SetRenderCustomDepth(true);
	MeshComponent->SetCustomDepthStencilValue(CUSTOM_STENCIL_XRAY);
}

void ATestXRayActor::DeactivateXRay()
{
	MeshComponent->SetRenderCustomDepth(false);
}

void ATestXRayActor::BeginPlay()
{
	Super::BeginPlay();
	
}
