// Copyright OneBee Studios. All rights reserved.

#include "Core/NALobbyStringCodec.h"

#include "Misc/Base64.h"

namespace NALobbyStringCodec
{
FString Encode(const FString& Str)
{
	// FString을 UTF-8 바이트로 바꾼 뒤(TCHAR_TO_UTF8과 같은 변환) Base64로 인코딩
	return FBase64::Encode(Str);
}

bool Decode(const FString& EncodedStr, FString& OutStr)
{
	OutStr.Reset();

	if (EncodedStr.IsEmpty() == true)
	{
		return false;
	}

	// Base64를 풀어 나온 UTF-8 바이트를 FString으로 변환(UTF8_TO_TCHAR와 같은 변환)
	if (FBase64::Decode(EncodedStr, OutStr) == false)
	{
		OutStr.Reset();
		return false;
	}

	return OutStr.IsEmpty() == false;
}
} // namespace NALobbyStringCodec
