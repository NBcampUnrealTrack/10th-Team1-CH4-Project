// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/LocalPlayerSubsystem.h"

#include "PlayerEventManager.generated.h"

// 조작 가이드 토글 이벤트
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnKeyGuideToggled,
	bool // bExpanded
);

UCLASS()
class NINJAACADEMY_API UPlayerEventManager : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	// 이 액터를 조종하는 로컬 플레이어의 허브
	// 원격 플레이어 또는 AI면 nullptr 반환
	static UPlayerEventManager* Get(const AActor* Context);

	// ==============================
	// 조작 가이드
public:
	// 조작 가이드 확장 여부 반환
	FORCEINLINE bool IsKeyGuideExpanded() const { return bIsKeyGuideExpanded; };

	// 조작 가이드 토글
	void ToggleKeyGuide();

public:
	// 조작 가이드 토글 이벤트
	FOnKeyGuideToggled OnKeyGuideToggled;

protected:
	// 조작 가이드 확장 여부
	bool bIsKeyGuideExpanded = true;
};
