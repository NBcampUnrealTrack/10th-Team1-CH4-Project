// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Spawn/DisguiseAnimalSpawner.h"
#include "Components/BoxComponent.h"
#include "AI/NAAnimalBase.h"

ADisguiseAnimalSpawner::ADisguiseAnimalSpawner()
{

}

FTransform ADisguiseAnimalSpawner::FindRandomTransform()
{
	const FBoxSphereBounds BoxBounds = SpawnArea->Bounds;
	FVector BoxOrigin = BoxBounds.Origin;
	FVector BoxExtent = BoxBounds.BoxExtent;

	FVector SpawnLocation = BoxOrigin + FVector(FMath::FRandRange(-BoxExtent.X, BoxExtent.X), FMath::FRandRange(-BoxExtent.Y, BoxExtent.Y), 0.f);
	FRotator SpawnRotation = FRotator(0.f, FMath::FRandRange(0.f, 360.0f), 0.f);

	return FTransform(SpawnRotation, SpawnLocation, FVector::OneVector);
}

bool ADisguiseAnimalSpawner::IsValidSpawnClass(UClass* SpawnClass)
{
	return SpawnClass != nullptr && SpawnClass->IsChildOf(ANAAnimalBase::StaticClass());
}
