// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineSessionSettings.h"

#include "RoomInfo.generated.h"

USTRUCT()
struct FRoomInfo
{
	GENERATED_BODY()

public:
	// 방장 게임 닉네임
	UPROPERTY()
	FString HostNickname;

	// 현재 인원
	UPROPERTY()
	int32 CurrentPlayers = 0;

	// 최대 인원
	UPROPERTY()
	int32 MaxPlayers = 0;

	// 방 참가에 사용할 세션 검색 결과 (리플렉션 대상이 아니므로 UPROPERTY 없음)
	FOnlineSessionSearchResult SearchResult;
};
