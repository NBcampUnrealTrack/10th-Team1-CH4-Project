// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

class UObject;

// 서버와 클라이언트가 같은 기준으로 쓰는 시간
// 쿨타임처럼 서버가 판정하고 클라이언트가 표시하는 값은 이 시간으로 주고받는다.
namespace NAServerTime
{
// 서버 월드 시간(초). 서버에서는 월드 시간과 같고, 클라이언트에서는 GameState가 동기화한 서버 시간
// GameState가 아직 없으면 로컬 월드 시간을 반환한다.
NINJAACADEMY_API double GetServerWorldTime(const UObject* WorldContextObject);
} // namespace NAServerTime
