// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class EMiniGameCommand : uint8
{
	ArrowUp UMETA(DisplayName = "Arrow Up"),
	ArrowDown UMETA(DisplayName = "Arrow Down"),
	ArrowLeft UMETA(DisplayName = "Arrow Left"),
	ArrowRight UMETA(DisplayName = "Arrow Right")
};
