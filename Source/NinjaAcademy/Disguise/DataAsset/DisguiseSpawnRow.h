#pragma once

#include "Engine/DataTable.h"
#include "Engine/DataTable.h"
#include "DisguiseSpawnRow.generated.h"

USTRUCT(BlueprintType)
struct NINJAACADEMY_API FDisguiseSpawnRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TSoftClassPtr<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "3"))
	int32 MinSpawnCount;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	int32 MaxSpawnCount;
};
