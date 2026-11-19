#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "DisguisePointRow.generated.h"

USTRUCT(BlueprintType)
struct NINJAACADEMY_API FDisguisePointRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	int32 Point = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	FText DisplayName;
};
