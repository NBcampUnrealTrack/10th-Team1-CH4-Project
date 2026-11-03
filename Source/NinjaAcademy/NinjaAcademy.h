// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#define CUSTOM_STENCIL_HIGHLIGHT 250
#define CUSTOM_STENCIL_EXTRA 251
#define CUSTOM_STENCIL_CLAIRVOYANT 252

UENUM(BlueprintType)
enum class EMiniGameCommand : uint8
{
	ArrowUp UMETA(DisplayName = "Arrow Up"),
	ArrowDown UMETA(DisplayName = "Arrow Down"),
	ArrowLeft UMETA(DisplayName = "Arrow Left"),
	ArrowRight UMETA(DisplayName = "Arrow Right")
};
