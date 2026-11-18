// Copyright OneBee Studios. All rights reserved.

#include "UI/NASkillSlotWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/NAServerTime.h"
#include "Manager/PlayerEventManager.h"
#include "UI/Common/NAPanel.h"
#include "UI/Common/NAProgressBar.h"

#define LOCTEXT_NAMESPACE "NASkillSlotWidget"

void UNASkillSlotWidget::SetBlocked(bool bInBlocked)
{
	if (bBlocked == bInBlocked)
	{
		return;
	}

	bBlocked = bInBlocked;

	// 현재 상태(준비 / 쿨타임)를 유지한 채 표시만 다시 적용
	if (bIsCooling == true)
	{
		EnterCooling(CooldownEndServerTime, CooldownDuration);
	}
	else
	{
		EnterReady();
	}
}

void UNASkillSlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (Txt_Name != nullptr)
	{
		Txt_Name->SetText(UEnum::GetDisplayValueAsText(Skill));
	}

	// 키 아이콘: 이미지가 없으면 숨김
	if (Img_Key != nullptr)
	{
		if (KeyIconResource != nullptr)
		{
			Img_Key->SetBrushResourceObject(KeyIconResource);
			Img_Key->SetDesiredSizeOverride(KeyIconSize);
			Img_Key->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_Key->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	EnterReady();
}

void UNASkillSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwningPlayer());
	if (IsValid(PlayerEventManager) == false)
	{
		return;
	}

	PlayerEventManager->OnSkillCooldownStarted.AddUObject(this, &ThisClass::HandleSkillCooldownStarted);
	PlayerEventManager->OnSkillCooldownReset.AddUObject(this, &ThisClass::HandleSkillCooldownReset);

	// 위젯이 늦게 생겼을 때: 이미 진행 중인 쿨타임 반영
	double EndServerTime = 0.0;
	float Duration = 0.f;
	if (PlayerEventManager->GetSkillCooldown(Skill, EndServerTime, Duration) == true)
	{
		EnterCooling(EndServerTime, Duration);
	}
	else
	{
		EnterReady();
	}
}

void UNASkillSlotWidget::NativeDestruct()
{
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwningPlayer()))
	{
		PlayerEventManager->OnSkillCooldownStarted.RemoveAll(this);
		PlayerEventManager->OnSkillCooldownReset.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UNASkillSlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bIsCooling == true)
	{
		UpdateCooling();
	}
}

void UNASkillSlotWidget::HandleSkillCooldownStarted(ESkillType InSkill, double EndServerTime, float Duration)
{
	if (InSkill != Skill)
	{
		return;
	}

	EnterCooling(EndServerTime, Duration);
}

void UNASkillSlotWidget::HandleSkillCooldownReset(ESkillType InSkill)
{
	if (InSkill != Skill)
	{
		return;
	}

	EnterReady();
}

void UNASkillSlotWidget::EnterReady()
{
	bIsCooling = false;
	DisplayedSeconds = INDEX_NONE;

	// 디자이너에서 만드는 중이면 일부 위젯이 아직 없을 수 있음
	if (AreWidgetsBound() == false)
	{
		return;
	}

	ApplyBlockedAppearance(ReadyColor, 1.f);
	Txt_Seconds->SetVisibility(ESlateVisibility::Collapsed);
	Txt_Status->SetText(bBlocked == true ? BlockedText : ReadyText);
	NAPB_Cooldown->SetPercent(1.f);
}

void UNASkillSlotWidget::EnterCooling(double InEndServerTime, float InDuration)
{
	if (InDuration <= 0.f || InEndServerTime <= GetServerTime())
	{
		EnterReady();
		return;
	}

	bIsCooling = true;
	CooldownEndServerTime = InEndServerTime;
	CooldownDuration = InDuration;
	DisplayedSeconds = INDEX_NONE;

	// 디자이너에서 만드는 중이면 일부 위젯이 아직 없을 수 있음
	if (AreWidgetsBound() == false)
	{
		return;
	}

	ApplyBlockedAppearance(CoolingColor, CoolingNameOpacity);
	Txt_Seconds->SetVisibility(ESlateVisibility::HitTestInvisible);

	UpdateCooling();
}

void UNASkillSlotWidget::UpdateCooling()
{
	const double Remaining = CooldownEndServerTime - GetServerTime();
	if (Remaining <= 0.0)
	{
		EnterReady();
		return;
	}

	// 디자이너에서 만드는 중이면 일부 위젯이 아직 없을 수 있음
	if (AreWidgetsBound() == false)
	{
		return;
	}

	// 지난 비율만큼 막대가 다시 차오름
	NAPB_Cooldown->SetPercent(1.f - static_cast<float>(Remaining / CooldownDuration));

	// 초 단위가 바뀔 때만 텍스트 갱신
	const int32 Seconds = FMath::CeilToInt32(Remaining);
	if (Seconds != DisplayedSeconds)
	{
		DisplayedSeconds = Seconds;
		Txt_Seconds->SetText(FText::AsNumber(Seconds));
		Txt_Status->SetText(FText::Format(CoolingFormat, Seconds));
	}
}

void UNASkillSlotWidget::ApplyBlockedAppearance(const FLinearColor& UnblockedFillColor, float UnblockedNameOpacity)
{
	NAPanel_Slot->SetFillColor(bBlocked == true ? BlockedColor : UnblockedFillColor);
	Txt_Name->SetRenderOpacity(bBlocked == true ? BlockedNameOpacity : UnblockedNameOpacity);

	if (Cover_Lock != nullptr)
	{
		Cover_Lock->SetVisibility(bBlocked == true ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

bool UNASkillSlotWidget::AreWidgetsBound() const
{
	return NAPanel_Slot != nullptr
		&& Txt_Name != nullptr
		&& Txt_Seconds != nullptr
		&& Txt_Status != nullptr
		&& NAPB_Cooldown != nullptr;
}

double UNASkillSlotWidget::GetServerTime() const
{
	return NAServerTime::GetServerWorldTime(this);
}

#undef LOCTEXT_NAMESPACE
