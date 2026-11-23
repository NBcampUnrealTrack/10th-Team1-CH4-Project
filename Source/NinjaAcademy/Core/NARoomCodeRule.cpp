// Copyright OneBee Studios. All rights reserved.

#include "Core/NARoomCodeRule.h"

#include "Math/RandomStream.h"
#include "Misc/Guid.h"

namespace NARoomCodeRule
{
FString Generate()
{
	// 중복 생성 방지를 위해 GUID로 시드 생성
	FRandomStream Stream(static_cast<int32>(GetTypeHash(FGuid::NewGuid())));

	const int32 CharCount = FCString::Strlen(AllowedChars);

	FString Result;
	Result.Reserve(Length);

	for (int32 Index = 0; Index < Length; ++Index)
	{
		Result.AppendChar(AllowedChars[Stream.RandRange(0, CharCount - 1)]);
	}

	return Result;
}
} // namespace NARoomCodeRule
