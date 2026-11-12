// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "Components/WidgetComponent.h"
#include "Engine/TimerHandle.h"

#include "NAPlayerNameComponent.generated.h"

// 캐릭터의 닉네임을 머리 위 위젯에 표시하는 컴포넌트.
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class NINJAACADEMY_API UNAPlayerNameComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	// 화면 공간에 표시할 이름표의 기본 크기와 기준점을 설정한다.
	UNAPlayerNameComponent();

public:
	void SetProfessorNickname();
	void SetNicknameReady(bool bIsReady);

protected:
	// 첫 표시를 갱신하고 늦게 복제되는 닉네임을 확인할 타이머를 시작한다.
	virtual void BeginPlay() override;

	// 캐릭터가 제거되거나 레벨을 나갈 때 갱신 타이머를 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RefreshPlayerName();

	FTimerHandle RefreshTimer;
};
