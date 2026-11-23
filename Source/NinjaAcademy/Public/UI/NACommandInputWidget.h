// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NACommandInputWidget.generated.h"

class UMiniGameCommandSlot;
class UHorizontalBox;
class UTextBlock;
class UProgressBar;
enum class EMiniGameCommand : uint8;

UCLASS()
class NINJAACADEMY_API UNACommandInputWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 미니게임의 목표 커맨드를 입력 순서대로 화면에 표시함.
	// InMiniGameDuration이 0 이하면 제한시간이 없는 것으로 보고 남은 시간 바를 숨김.
	void SetCommandSequence(const TArray<EMiniGameCommand>& Commands, float InMiniGameDuration);

	// 커맨드를 맞게 입력했을 때, 가장 앞의 커맨드를 제거함.
	void PopFrontCommand();

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 위젯 초기화
	void InitializeCommandContainer(int32 CommandLength, float InMiniGameDuration);
	void ClearContainer();

	// 남은 시간 비율(0~1)에 맞는 시간 막대 색
	FLinearColor GetTimeBarColor(float RemainingRatio) const;

protected:
	// 위젯 바인딩
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> HorizontalBox_CommandContainer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> ProgressBar_RemainingTime;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UMiniGameCommandSlot> MiniGameCommandSlotClass;

	UPROPERTY()
	TArray<TObjectPtr<UMiniGameCommandSlot>> CommandSlots;

	/* Settings - Command Slot */
protected:
	// 커맨드 슬롯 사이 간격
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandInput|Slot", meta = (ClampMin = "0.0"))
	float CommandSlotSpacing = 16.f;

	/* Settings - Time Bar */
protected:
	// 남은 시간 비율이 이 값 이하면 위험 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandInput|TimeBar", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DangerTimeRatio = 0.3f;

	// 남은 시간 비율이 이 값 미만이면 주의 색, 이상이면 여유 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandInput|TimeBar", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WarningTimeRatio = 0.6f;

	// 시간이 넉넉할 때 막대 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandInput|TimeBar")
	FLinearColor SafeTimeColor = FLinearColor::FromSRGBColor(FColor(0x7B, 0xD8, 0x4E));

	// 시간이 절반쯤 남았을 때 막대 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandInput|TimeBar")
	FLinearColor WarningTimeColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0xCB, 0x3D));

	// 시간이 얼마 안 남았을 때 막대 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandInput|TimeBar")
	FLinearColor DangerTimeColor = FLinearColor::FromSRGBColor(FColor(0xF2, 0x54, 0x5B));

private:
	FTimerHandle RemainingTimeBarHandle;
	float TimerDuration = 0.f;
};
