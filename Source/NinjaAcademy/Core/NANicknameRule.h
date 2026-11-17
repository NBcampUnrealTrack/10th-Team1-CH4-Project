// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

class UGameInstance;

// 닉네임 입력 규칙. UI 입력창과 서버 검증에 같은 규칙 적용
// 허용 문자: 한글, 영문(대소문자), 숫자, 특수문자
// 비허용 문자: 공백
// 길이: 한글은 2, 영문/숫자는 1로 계산
namespace NANicknameRule
{
// 설정을 읽지 못할 때만 쓰는 폴백. 실제 값은 FNASystemData::NicknameMaxWeight
constexpr int32 DefaultMaxWeight = 16;

// GameSettingManager에서 닉네임 최대 길이를 읽지 못하면 DefaultMaxWeight로 설정
NINJAACADEMY_API int32 GetMaxWeight(const UGameInstance* GameInstance);

inline bool IsHangul(const TCHAR Ch)
{
	return (Ch >= 0xAC00 && Ch <= 0xD7A3)     // 완성형 음절
		   || (Ch >= 0x3130 && Ch <= 0x318F); // 호환 자모(ㄱ, ㅏ 등). IME 조합 중에 이 영역으로 들어올 수 있어서 허용
}

// FChar::IsAlnum은 비 ASCII 문자까지 통과시킬 수 있어서 범위를 직접 지정
inline bool IsAsciiAlnum(const TCHAR Ch)
{
	return (Ch >= TEXT('0') && Ch <= TEXT('9')) || (Ch >= TEXT('A') && Ch <= TEXT('Z')) || (Ch >= TEXT('a') && Ch <= TEXT('z'));
}

inline bool IsAllowedChar(const TCHAR Ch)
{
	return !FChar::IsWhitespace(Ch); // 특수문자는 허용, 공백만 제외
}

inline int32 GetCharWeight(const TCHAR Ch)
{
	return IsHangul(Ch) ? 2 : 1;
}

// 허용되지 않는 문자는 제거하고, 가중치 합이 Max를 넘지 않는 가장 긴 앞부분만 남김
inline FString Sanitize(const FString& Str, const int32 Max)
{
	FString Result;
	Result.Reserve(Str.Len());

	int32 Total = 0;
	for (const TCHAR Ch : Str)
	{
		if (!IsAllowedChar(Ch))
		{
			continue;
		}

		const int32 Weight = GetCharWeight(Ch);
		if (Total + Weight > Max)
		{
			break;
		}

		Total += Weight;
		Result.AppendChar(Ch);
	}

	return Result;
}

constexpr const TCHAR* DefaultNickname = TEXT("Unknown");

// 세션 접속(ClientTravel) URL에 닉네임을 실어 보낼 때 쓰는 옵션 키. 예: "?Nickname=%ED%99%8D..."
// 클라이언트(UNAAdvancedFriendsGameInstance::TravelToSession)와 서버(ANALobbyGameMode::InitNewPlayer)가 공유
constexpr const TCHAR* ConnectOptionKey = TEXT("Nickname");

// 규칙에 맞게 정리하고, 결과가 비어 있으면 기본 닉네임으로 대체
inline FString SanitizeOrDefault(const FString& Str, const int32 Max)
{
	FString Result = Sanitize(Str, Max);
	return Result.IsEmpty() ? FString(DefaultNickname) : Result;
}

// 편의 오버로드: GameSettingManager의 최대 길이를 읽어서 적용
NINJAACADEMY_API FString Sanitize(const UGameInstance* GameInstance, const FString& Str);
NINJAACADEMY_API FString SanitizeOrDefault(const UGameInstance* GameInstance, const FString& Str);
} // namespace NANicknameRule
