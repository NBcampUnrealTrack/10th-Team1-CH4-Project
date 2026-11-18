// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

// Steam 로비 데이터용 문자열 변환
// OnlineSubsystemSteam은 로비 값을 UTF-8로 저장하지만, 직접 추가한 문자열 키는 ANSI로 읽어서
// ASCII가 아닌 문자(한글, 일본어, 이모지 등)가 깨짐
// 그래서 UTF-8 바이트를 Base64로 바꿔 영문, 숫자, +, /, = 만 보내고, 받을 때 다시 풀어서 사용
namespace NALobbyStringCodec
{
// 문자열을 UTF-8 바이트로 바꾼 뒤 Base64로 인코딩
NINJAACADEMY_API FString Encode(const FString& Str);

// Encode로 인코딩한 문자열 복원 (비어 있거나, Base64 형식이 아니거나, 복원 결과가 비어 있으면 false)
NINJAACADEMY_API bool Decode(const FString& EncodedStr, FString& OutStr);
} // namespace NALobbyStringCodec
