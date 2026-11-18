// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameSettingType.generated.h"

// 로비 게임 설정 UI의 한 줄(Row)이 바꾸는 값
// DisplayName이 Row의 이름 텍스트로 그대로 쓰인다.
UENUM(BlueprintType)
enum class EGameSettingType : uint8
{
	TargetProfessorCount UMETA(DisplayName = "교수 수"),
	MinPassScore UMETA(DisplayName = "합격 점수"),
	PreparationDuration UMETA(DisplayName = "준비 시간"),
	PlayDuration UMETA(DisplayName = "게임 시간"),
};
