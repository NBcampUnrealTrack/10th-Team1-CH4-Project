// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Spawn/DisguiseObjectSpawner.h"
#include "Components/BoxComponent.h"
#include "Disguise/NADisguiseObject.h"

ADisguiseObjectSpawner::ADisguiseObjectSpawner()
{
}

FTransform ADisguiseObjectSpawner::FindRandomTransform()
{
	const FBoxSphereBounds BoxBounds = SpawnArea->Bounds;
	FVector BoxOrigin = BoxBounds.Origin;
	FVector BoxExtent = BoxBounds.BoxExtent;

	float RandomX = FMath::FRandRange(-BoxExtent.X, BoxExtent.X);
	float RandomY = FMath::FRandRange(-BoxExtent.Y, BoxExtent.Y);

	FVector StartLocation = BoxOrigin + FVector(RandomX, RandomY, BoxExtent.Z);
	FVector EndLocation = BoxOrigin + FVector(RandomX, RandomY, -BoxExtent.Z);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, StartLocation, EndLocation, ECC_Visibility, Params);

	FVector SpawnLocation = EndLocation;
	FRotator SpawnRotation = FRotator::ZeroRotator;
	if (bHit)
	{
		SpawnLocation.Z = HitResult.ImpactPoint.Z + 30.0f;
		FRotator SlopeRotator = FRotationMatrix::MakeFromZ(HitResult.ImpactNormal).Rotator();

		SpawnRotation = SlopeRotator;
	}

	return FTransform(SpawnRotation, SpawnLocation, FVector::OneVector);
}

bool ADisguiseObjectSpawner::IsValidSpawnClass(UClass* SpawnClass)
{
	return SpawnClass != nullptr && SpawnClass->IsChildOf(ANADisguiseObject::StaticClass());
}
