// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/Enum/GameSettingType.h"
#include "NAGameSettingWidget.generated.h"

class UGameSettingManager;
class UNAGameSettingRowWidget;
struct FNAEditableData;

// 게임 설정 창. 안에 배치된 Row(UNAGameSettingRowWidget)들을 자동으로 찾아서 관리
// 방장: +/- 로 값 변경 → GameState로 복제 / 클라이언트: 보기만
UCLASS()
class NINJAACADEMY_API UNAGameSettingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetEditable(bool bEditable);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	// 모든 Row에 현재 값 표시 (설정이 바뀔 때마다 이벤트로 호출됨)
	void Refresh(const FNAEditableData& Data);

	// Row의 +/- 클릭 (방장만 처리)
	void HandleChangeRequested(EGameSettingType Type, float Delta);

	static float GetSettingValue(const FNAEditableData& Data, EGameSettingType Type);

	// GameSettingManager의 검증 Setter 호출 (범위 밖이면 false)
	static bool ApplySetting(UGameSettingManager* GameSettingManager, EGameSettingType Type, float NewValue);

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNAGameSettingRowWidget>> Rows;
};
