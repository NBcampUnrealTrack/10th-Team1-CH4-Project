// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "MovementLockMode.generated.h"

// 학생 캐릭터의 이동 고정 모드. 한 번에 하나의 모드만 적용된다.
UENUM()
enum class EMovementLockMode : uint8
{
	None UMETA(DisplayName = "없음"),
	RotationLock UMETA(DisplayName = "회전 고정"), // 캐릭터는 회전하지 않고 이동만 한다
	PositionLock UMETA(DisplayName = "위치 고정"), // 캐릭터는 이동하지 않고 A/D로 제자리 회전만 한다
};
