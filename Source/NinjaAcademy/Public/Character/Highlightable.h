// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Highlightable.generated.h"

// TODO: 프로토타이핑 끝나면 blueprintable 제거
// TODO: 들킴 상태 등이 필요하면 actor component로의 전환 고려
UINTERFACE(MinimalAPI, Blueprintable)
class UHighlightable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 액터의 윤곽선을 강조하는 기능을 제공하는 인터페이스.
 * 상호작용이 가능한 액터/투시 대상인 학생 등에서 구현해야 함.
 */
class NINJAACADEMY_API IHighlightable
{
	GENERATED_BODY()

public:
	// TODO: 프로토타이핑 끝나면 BlueprintImplementableEvent 제거하고 virtual 함수로 구현하도록 변경
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Highlightable")
	void HighlightActor(const int32 StencilValue);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Highlightable")
	void UnHighlightActor();
};
