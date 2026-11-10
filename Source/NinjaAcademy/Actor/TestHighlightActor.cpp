// Copyright OneBee Studios. All rights reserved.


#include "Actor/TestHighlightActor.h"

#include "NinjaAcademy.h"

ATestHighlightActor::ATestHighlightActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	SetRootComponent(RootSceneComponent);
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(RootSceneComponent);
}

void ATestHighlightActor::HighlightActor()
{
	MeshComponent->SetRenderCustomDepth(true);
	MeshComponent->SetCustomDepthStencilValue(CUSTOM_STENCIL_HIGHLIGHT);
}

void ATestHighlightActor::UnHighlightActor()
{
	MeshComponent->SetRenderCustomDepth(false);
}

void ATestHighlightActor::BeginPlay()
{
	Super::BeginPlay();
	
}
