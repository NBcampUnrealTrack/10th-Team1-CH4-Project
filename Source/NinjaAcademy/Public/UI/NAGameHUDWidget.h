// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"

#include "NAGameHUDWidget.generated.h"

class AGameStateBase;
class APawn;
class UDisguiseComponent;
class UNAPanel;
enum class EPlayerFormType : uint8;
enum class ERoleType : uint8;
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

// 남은 시간 표시 상태 (시간 패널 색, 단계 패널 선택에 사용)
UENUM(BlueprintType)
enum class EGameHUDTimerState : uint8
{
	None UMETA(DisplayName = "미지정"),
	Preparation UMETA(DisplayName = "준비 단계"),
	Play UMETA(DisplayName = "시험 중"),
	LastSeconds UMETA(DisplayName = "종료 임박"),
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
	void HandlePlayerFormChanged(EPlayerFormType Form);
	void UnbindPlayerForm();

	// 상태에 맞는 행동 패널 반환
	UWidget* GetActionPanel(EGameHUDActionState ActionState) const;

	// 행동 패널 표시 여부 설정
	void SetActionPanelsVisible(bool bVisible);

	// 남은 시간 표시 상태 적용 (시간 패널 색, 단계 패널). 상태가 바뀔 때만 적용
	void ApplyTimerState(EGameHUDTimerState TimerState);

	// 상태에 맞는 단계 패널 반환
	UWidget* GetTimerPanel(EGameHUDTimerState TimerState) const;

	// GameState 설정 핸들러
	void HandleGameStateSet(AGameStateBase* GameState);

	// 역할 별 인원 수 변경 핸들러
	void HandlePlayerRoleCountUpdated(ERoleType RoleType, int32 NewCount);

	// 남은 학생 수 변경 핸들러
	void HandleAliveStudentCountUpdated(int32 NewAliveStudentCount);

protected:
	FTimerHandle MatchTimerRefreshHandle;

	int32 DisplayedMatchSeconds = INDEX_NONE;
	EGameHUDTimerState DisplayedTimerState = EGameHUDTimerState::None;

protected:
	TWeakObjectPtr<UDisguiseComponent> ObservedDisguiseComponent;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MatchTimerText;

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

	// 남은 시간 패널 (상태에 따라 바탕색 변경)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAPanel> NAPanel_MatchTimer;

	// 시간 패널 위 단계 패널 전환 (준비 단계 / 시험 중 / 종료 임박)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WS_TimerPanels;

	// 단계별 패널 (모두 WS_TimerPanels의 직속 자식이어야 함)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> TimerPanel_Preparation;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> TimerPanel_Play;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> TimerPanel_LastSeconds;

	// 남은 학생 수
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_AliveStudentCount;

	// 전체 학생 수
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_TotalStudentCount;

	// 교수 수
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_ProfessorCount;

	/* Settings - Timer */
protected:
	// 준비 단계 시간 패널 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Timer")
	FLinearColor PreparationTimerColor = FLinearColor::White;

	// 시험 중 시간 패널 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Timer")
	FLinearColor PlayTimerColor = FLinearColor(FColor::FromHex(TEXT("FFCB3D")));

	// 마지막 구간 시간 패널 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Timer")
	FLinearColor LastSecondsTimerColor = FLinearColor(FColor::FromHex(TEXT("F2545B")));

	// 시험 중 남은 시간이 이 값 미만이면 마지막 구간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Timer", meta = (ClampMin = "0"))
	int32 LastSecondsThreshold = 30;
};
