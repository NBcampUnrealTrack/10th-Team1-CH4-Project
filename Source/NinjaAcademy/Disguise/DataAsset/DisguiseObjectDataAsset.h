// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Disguise/DataAsset/DisguiseDataAsset.h"

#include "DisguiseObjectDataAsset.generated.h"

/**
 *
 */
UCLASS()
class NINJAACADEMY_API UDisguiseObjectDataAsset : public UDisguiseDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TObjectPtr<UStaticMesh> PartialMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	float MeshHeight;
};
