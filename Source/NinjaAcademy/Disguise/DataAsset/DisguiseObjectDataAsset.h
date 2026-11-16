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

	// 변신 미니게임 결과가 Partial일 때 대신 변신하는 어설픈 메시. 비어 있으면 Mesh로 변신한다.
	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TObjectPtr<UStaticMesh> FailMesh;
};
