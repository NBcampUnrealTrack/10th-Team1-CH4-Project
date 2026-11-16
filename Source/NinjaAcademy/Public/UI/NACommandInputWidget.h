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

protected:
	// 위젯 바인딩
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> HorizontalBox_CommandContainer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> ProgressBar_RemainingTime;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UMiniGameCommandSlot> MiniGameCommandSlotClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FLinearColor HeadCommandColor = FLinearColor(0.3f, 0.5f, 0.9f, 1.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FLinearColor NormalCommandColor = FLinearColor(0.61f, 0.73f, 1.f, 1.f);

	UPROPERTY()
	TArray<TObjectPtr<UMiniGameCommandSlot>> CommandSlots;

private:
	FTimerHandle RemainingTimeBarHandle;
	float TimerDuration = 0.f;
};
