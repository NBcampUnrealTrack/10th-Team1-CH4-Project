// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

// 방 코드 규칙. 방 코드 생성과 입력창, 세션 검색에 같은 규칙 적용
// 길이: 6 (모든 클라이언트에서 동일한 값 사용)
// 허용 문자: 숫자(0~9), 영문 대문자(A~Z)
namespace NARoomCodeRule
{
// 방 코드 글자 수
constexpr int32 Length = 6;

// 방 코드 생성에 쓰는 문자 집합 (숫자 + 영문 대문자)
constexpr const TCHAR* AllowedChars = TEXT("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ");

// FChar::IsAlnum은 비 ASCII 문자까지 통과시킬 수 있어서 범위를 직접 지정
inline bool IsAllowedChar(const TCHAR Char)
{
	return (Char >= TEXT('0') && Char <= TEXT('9')) ||
		   (Char >= TEXT('A') && Char <= TEXT('Z'));
}

// 소문자를 대문자로 바꾸고, 허용되지 않는 문자는 제거한 뒤 앞에서부터 Length 길이만 남긴다.
inline FString Sanitize(const FString& Str)
{
	FString Result;
	Result.Reserve(Length);

	for (const TCHAR RawChar : Str)
	{
		// 영문인 경우, 소문자 -> 대문자 전환
		const TCHAR Char = (RawChar >= TEXT('a') && RawChar <= TEXT('z'))
							   ? static_cast<TCHAR>(RawChar - TEXT('a') + TEXT('A'))
							   : RawChar;

		if (IsAllowedChar(Char) == false)
		{
			continue;
		}

		Result.AppendChar(Char);

		if (Result.Len() >= Length)
		{
			break;
		}
	}

	return Result;
}

// 규칙에 완전히 맞는 방 코드인지 확인 (Sanitize 없이 그대로 검사)
inline bool IsValidCode(const FString& Code)
{
	if (Code.Len() != Length)
	{
		return false;
	}

	for (const TCHAR Char : Code)
	{
		if (IsAllowedChar(Char) = false)
		{
			return false;
		}
	}

	return true;
}

// 규칙에 맞는 무작위 방 코드 생성
NINJAACADEMY_API FString Generate();
} // namespace NARoomCodeRule
