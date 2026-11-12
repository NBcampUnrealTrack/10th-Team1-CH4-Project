// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

UENUM()
enum class EMiniGameResult : uint8
{
	Fail,    // 맞힌 커맨드가 절반 미만: 변신하지 않음
	Partial, // 맞힌 커맨드가 절반 이상, 전체 미만: 변신하고 변신 점수의 절반 획득
	Success, // 모든 커맨드를 맞힘: 변신하고 변신 점수 전부 획득
};
