// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAPhaseStartBannerWidget.generated.h"

enum class EGamePhase : uint8;
enum class ERoleType : uint8;
class UTextBlock;
class UWidget;
class UWidgetAnimation;
class UWidgetSwitcher;

UCLASS()
class NINJAACADEMY_API UNAPhaseStartBannerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 단계와 역할에 맞는 안내 패널을 표시하고, 설명 형식 문구의 {PreparationSeconds}, {MinPassScore}를 값으로 채운다.
	// 맞는 패널이 없으면(준비/시험 단계가 아니거나 역할 미지정) false
	bool SetPhaseAndRole(
		EGamePhase Phase,
		ERoleType Role,
		int32 PreparationSeconds,
		int32 MinPassScore);

protected:
	// 등장 연출 재생, 자동 숨김 예약
	virtual void NativeConstruct() override;

	// 자동 숨김 예약 취소
	virtual void NativeDestruct() override;

	// 퇴장 연출이 끝나면 화면에서 제거
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) override;

private:
	// 단계와 역할에 맞는 패널 반환
	UWidget* GetRolePanel(EGamePhase Phase, ERoleType Role) const;

	// 표시 시간이 끝나면 퇴장 연출 후 제거 (퇴장 연출이 없으면 바로 제거)
	void HandleDisplayTimeExpired();

	/* Settings */
private:
	// 표시된 뒤 퇴장 연출을 시작할 때까지의 시간 (0이면 자동으로 숨기지 않음)
	UPROPERTY(EditAnywhere, Category = "PhaseStartBanner", meta = (ClampMin = "0.0", Units = "s"))
	float DisplayDuration = 2.5f;

	// 단계·역할별 설명 형식 문구 ({PreparationSeconds}: 준비 시간(초), {MinPassScore}: 합격 최소 점수)
	UPROPERTY(EditAnywhere, Category = "PhaseStartBanner|Text")
	FText PreparationStudentDescFormat = NSLOCTEXT("NAPhaseStartBanner", "PreparationStudentDesc", "{PreparationSeconds}초 동안 교수님에게 보이지 않아요.");

	UPROPERTY(EditAnywhere, Category = "PhaseStartBanner|Text")
	FText PreparationProfessorDescFormat = NSLOCTEXT("NAPhaseStartBanner", "PreparationProfessorDesc", "{PreparationSeconds}초 동안 시험장을 둘러보세요.");

	UPROPERTY(EditAnywhere, Category = "PhaseStartBanner|Text")
	FText PlayStudentDescFormat = NSLOCTEXT("NAPhaseStartBanner", "PlayStudentDesc", "들키지 말고 {MinPassScore}점 이상 모으세요.");

	UPROPERTY(EditAnywhere, Category = "PhaseStartBanner|Text")
	FText PlayProfessorDescFormat = NSLOCTEXT("NAPhaseStartBanner", "PlayProfessorDesc", "한 명도 합격하지 못하게 막으세요.");

	/* Widgets */
private:
	// 단계·역할별 패널 전환
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WS_RolePanels;

	// 단계·역할별 패널 (모두 WS_RolePanels의 직속 자식이어야 함)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> RolePanel_PreparationStudent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> RolePanel_PreparationProfessor;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> RolePanel_PlayStudent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> RolePanel_PlayProfessor;

	// 단계·역할별 설명 (설명 형식 문구를 값으로 채워 표시)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Desc_PreparationStudent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Desc_PreparationProfessor;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Desc_PlayStudent;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Desc_PlayProfessor;

	// 등장 연출 (WBP에 같은 이름의 애니메이션이 있으면 표시될 때 재생)
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Intro;

	// 퇴장 연출 (WBP에 같은 이름의 애니메이션이 있으면 표시 시간이 끝날 때 재생)
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Outro;

	/* State */
private:
	FTimerHandle DisplayTimerHandle;
};
