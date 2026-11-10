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
	StaticMesh->SetCollisionObjectType(ECollisionChannel::ECC_PhysicsBody);
	StaticMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	StaticMesh->SetSimulatePhysics(true);
	StaticMesh->SetEnableGravity(true);
}

void ANADisguiseObject::BeginPlay()
{
	Super::BeginPlay();
	
}

bool ANADisguiseObject::CanDisguise_Implementation(AActor* Player) const
{
	if (Player == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Player is Invalid"));
		return false;
	}

	const FBoxSphereBounds Bounds = StaticMesh->Bounds;
	FVector BoxExtent = Bounds.BoxExtent;
	FVector CenterLocation = Player->GetActorLocation();
	FQuat QuatRotation = Player->GetActorRotation().Quaternion();

	TArray<FOverlapResult> OverlapResults;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Player);

	bool bIsOverlapeed = GetWorld()->OverlapMultiByChannel(
		OverlapResults,
		CenterLocation,
		QuatRotation,
		ECollisionChannel::ECC_Pawn,
		FCollisionShape::MakeBox(BoxExtent),
		Params);

	if (bIsOverlapeed)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, FString::Printf(TEXT("OverlapSomething")));
		return false;
	}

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

