// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

UENUM()
enum class EGameEndReason : uint8
{
	TimerExpired,            // 제한 시간 만료
	AllStudentsEliminated,   // 생존한 학생이 모두 탈락
	AllProfessorsEliminated, // 남은 교수가 모두 게임에서 이탈
};
