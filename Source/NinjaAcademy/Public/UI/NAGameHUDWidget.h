// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"

#include "NAGameHUDWidget.generated.h"

class APawn;
class UDisguiseComponent;
enum class EPlayerFormType : uint8;
class UTextBlock;
class UWidget;
class UWidgetSwitcher;

UENUM(BlueprintType)
enum class EGameHUDActionState : uint8
{
	Student,
	Professor,
	Animal,
	Object
};

UCLASS()
class NINJAACADEMY_API UNAGameHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 상태별 행동 패널 전환
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void SetActionState(EGameHUDActionState ActionState);

protected:
	// Pawn 변경 이벤트 구독 및 초기 패널 표시
	virtual void NativeConstruct() override;

	// Pawn 변경 이벤트 구독 해제
	virtual void NativeDestruct() override;

private:
	// 새 Pawn 유형에 따른 행동 패널 선택
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn);

	void RefreshMatchTimer();
	FTimerHandle MatchTimerRefreshHandle;
	int32 DisplayedMatchSeconds = INDEX_NONE;
	void HandlePlayerFormChanged(EPlayerFormType Form);
	void UnbindPlayerForm();

	// 상태에 맞는 행동 패널 반환
	UWidget* GetActionPanel(EGameHUDActionState ActionState) const;

protected:
	TWeakObjectPtr<UDisguiseComponent> ObservedDisguiseComponent;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MatchTimerText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WS_ActionPanels;

	// 상태별 행동 패널 (모두 WS_ActionPanels의 직속 자식이어야 함)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Panel_Student;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Panel_Professor;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Panel_Animal;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Panel_Object;
};
