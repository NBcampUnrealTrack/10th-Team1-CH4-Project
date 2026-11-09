// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

UENUM()
enum class EGamePhase : uint8
{
	None,        // 초기화되지 않은 상태
	MainMenu,    // 메인 메뉴 단계
	Lobby,       // 게임 시작 전 대기 및 플레이어 준비 단계
	Preparation, // 게임 시작 후 본격적인 플레이 전 준비 단계
	Play,        // 게임 진행 단계
	Finished     // 게임 종료 단계
};
