// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAActionPanelWidget.generated.h"

class APawn;
class UDisguiseComponent;
class UWidget;
class UWidgetSwitcher;
enum class EPlayerFormType : uint8;

// 행동(스킬) 패널 상태
UENUM(BlueprintType)
enum class EActionPanelState : uint8
{
	Student,
	Professor,
	Animal,
	Object
};

// 조종 중인 Pawn과 변신 상태에 맞는 행동(스킬) 패널을 표시하는 위젯 (로비 HUD, 게임 HUD 등과 함께 사용)
UCLASS()
class NINJAACADEMY_API UNAActionPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 상태별 행동 패널 전환
	UFUNCTION(BlueprintCallable, Category = "ActionPanel")
	void SetActionState(EActionPanelState ActionState);

	/* UUserWidget Interfaces */
protected:
	// Pawn 변경 이벤트 구독 및 초기 패널 표시
	virtual void NativeConstruct() override;

	// Pawn, 변신 상태 변경 이벤트 구독 해제
	virtual void NativeDestruct() override;

	/* Event Handlers */
protected:
	// 새 Pawn 유형에 따른 행동 패널 선택
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn);

	// 변신 상태에 따른 행동 패널 선택
	void HandlePlayerFormChanged(EPlayerFormType Form);

	/* Helpers */
protected:
	// 변신 상태 변경 이벤트 구독 해제
	void UnbindPlayerForm();

	// 상태에 맞는 행동 패널 반환
	UWidget* GetActionPanel(EActionPanelState ActionState) const;

	// 행동 패널 표시 여부 설정
	void SetActionPanelsVisible(bool bVisible);

	/* Members */
protected:
	// 변신 상태를 구독 중인 학생의 변신 컴포넌트
	TWeakObjectPtr<UDisguiseComponent> ObservedDisguiseComponent;

	/* Widgets */
protected:
	// 상태별 행동 패널 전환
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WS_ActionPanels;

	// 상태별 행동 패널 (모두 WS_ActionPanels의 직속 자식이어야 함)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ActionPanel_Student;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ActionPanel_Professor;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ActionPanel_Animal;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ActionPanel_Object;
};
