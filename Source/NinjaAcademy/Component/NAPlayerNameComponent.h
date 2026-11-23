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
	// 월드 공간에 표시할 이름표의 기본 크기와 기준점을 설정한다.
	// 월드 공간 위젯이라 원근에 따라 크기가 줄고, 벽 같은 지오메트리에 가려진다.
	UNAPlayerNameComponent();

public:
	void SetProfessorNickname();
	void SetNicknameReady(bool bIsReady);

protected:
	// 첫 표시를 갱신하고 늦게 복제되는 닉네임을 확인할 타이머를 시작한다.
	virtual void BeginPlay() override;

	// 캐릭터가 제거되거나 레벨을 나갈 때 갱신 타이머를 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 매 프레임 이름표가 로컬 플레이어의 카메라를 정면으로 바라보도록 회전시킨다.
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void RefreshPlayerName();

	FTimerHandle RefreshTimer;
};
