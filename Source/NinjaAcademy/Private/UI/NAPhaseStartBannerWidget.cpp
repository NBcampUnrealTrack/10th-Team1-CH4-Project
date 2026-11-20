// Copyright OneBee Studios. All rights reserved.

#include "UI/NAPhaseStartBannerWidget.h"

#include "TimerManager.h"

#include "Animation/WidgetAnimation.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Data/Enum/GamePhase.h"
#include "Data/Enum/RoleType.h"

namespace
{
// 형식 문구를 값으로 채워 표시
void SetFormattedText(UTextBlock* TextBlock, const FText& Format, const FFormatNamedArguments& Args)
{
	if (TextBlock)
	{
		TextBlock->SetText(FText::Format(Format, Args));
	}
}
} // namespace

void UNAPhaseStartBannerWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Anim_Intro)
	{
		PlayAnimation(Anim_Intro);
	}

	if (DisplayDuration > 0.f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(DisplayTimerHandle, this, &ThisClass::HandleDisplayTimeExpired, DisplayDuration, false);
		}
	}
}

void UNAPhaseStartBannerWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}

	Super::NativeDestruct();
}

void UNAPhaseStartBannerWidget::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation)
{
	Super::OnAnimationFinished_Implementation(Animation);

	if (Animation && Animation == Anim_Outro)
	{
		RemoveFromParent();
	}
}

bool UNAPhaseStartBannerWidget::SetPhaseAndRole(
	EGamePhase Phase,
	ERoleType Role,
	int32 PreparationSeconds,
	int32 MinPassScore)
{
	UWidget* RolePanel = GetRolePanel(Phase, Role);
	if (!RolePanel)
	{
		return false;
	}

	WS_RolePanels->SetActiveWidget(RolePanel);

	FFormatNamedArguments Args;
	Args.Add(TEXT("PreparationSeconds"), FText::AsNumber(PreparationSeconds));
	Args.Add(TEXT("MinPassScore"), FText::AsNumber(MinPassScore));

	SetFormattedText(Txt_Desc_PreparationStudent, PreparationStudentDescFormat, Args);
	SetFormattedText(Txt_Desc_PreparationProfessor, PreparationProfessorDescFormat, Args);
	SetFormattedText(Txt_Desc_PlayStudent, PlayStudentDescFormat, Args);
	SetFormattedText(Txt_Desc_PlayProfessor, PlayProfessorDescFormat, Args);

	return true;
}

UWidget* UNAPhaseStartBannerWidget::GetRolePanel(EGamePhase Phase, ERoleType Role) const
{
	const bool bStudent = Role == ERoleType::Student;
	const bool bProfessor = Role == ERoleType::Professor;

	switch (Phase)
	{
	case EGamePhase::Preparation:
		return bStudent ? RolePanel_PreparationStudent : bProfessor ? RolePanel_PreparationProfessor
																	: nullptr;
	case EGamePhase::Play:
		return bStudent ? RolePanel_PlayStudent : bProfessor ? RolePanel_PlayProfessor
															 : nullptr;
	default:
		return nullptr;
	}
}

void UNAPhaseStartBannerWidget::HandleDisplayTimeExpired()
{
	if (Anim_Outro)
	{
		PlayAnimation(Anim_Outro);
		return;
	}

	RemoveFromParent();
}
