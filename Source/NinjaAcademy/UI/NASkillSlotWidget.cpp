// Copyright OneBee Studios. All rights reserved.

#include "UI/NASkillSlotWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/NAGameState.h"
#include "Core/NAServerTime.h"
#include "Manager/GameEventManager.h"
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

	RefreshAppearance();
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

	// 게임 단계에 따른 잠금 (예: 준비 단계의 교수 스킬). 아래에서 준비 / 쿨타임 상태를 적용할 때 함께 표시된다.
	if (UGameEventManager* GameEventManager = IsValid(GetGameInstance()) ? GetGameInstance()->GetSubsystem<UGameEventManager>() : nullptr)
	{
		GameEventManager->OnGamePhaseUpdated.AddUObject(this, &ThisClass::HandleGamePhaseUpdated);
	}
	bPhaseBlocked = ShouldBlockForPhase();

	UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwningPlayer());
	if (IsValid(PlayerEventManager) == false)
	{
		EnterReady();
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

	if (UGameEventManager* GameEventManager = IsValid(GetGameInstance()) ? GetGameInstance()->GetSubsystem<UGameEventManager>() : nullptr)
	{
		GameEventManager->OnGamePhaseUpdated.RemoveAll(this);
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

void UNASkillSlotWidget::HandleGamePhaseUpdated(EGamePhase NewGamePhase)
{
	// GameState는 단계 값을 바꾼 뒤 이 이벤트를 보내므로 GameState에서 다시 계산한다.
	SetPhaseBlocked(ShouldBlockForPhase());
}

void UNASkillSlotWidget::SetPhaseBlocked(bool bInPhaseBlocked)
{
	if (bPhaseBlocked == bInPhaseBlocked)
	{
		return;
	}

	bPhaseBlocked = bInPhaseBlocked;

	RefreshAppearance();
}

bool UNASkillSlotWidget::ShouldBlockForPhase() const
{
	const UWorld* World = GetWorld();
	const ANAGameState* NAGameState = IsValid(World) ? World->GetGameState<ANAGameState>() : nullptr;

	// 스킬을 쓰는 단계가 아니면(단계를 아직 모를 때, 결과 화면 등) 잠그지 않는다.
	// 클라이언트는 맵 시작 직후 GameState가 복제되기 전이라, 여기서 잠그면 잠금 표시가 잠깐 깜빡인다.
	if (!IsValid(NAGameState) || NAGameState->IsSkillUsablePhase() == false)
	{
		return false;
	}

	return NAGameState->IsSkillUsablePhase(Skill) == false;
}

void UNASkillSlotWidget::RefreshAppearance()
{
	if (bIsCooling == true)
	{
		EnterCooling(CooldownEndServerTime, CooldownDuration);
	}
	else
	{
		EnterReady();
	}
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
	if (bBlocked == true)
	{
		Txt_Status->SetText(BlockedText);
	}
	else if (bPhaseBlocked == true)
	{
		Txt_Status->SetText(PhaseBlockedText);
	}
	else
	{
		Txt_Status->SetText(ReadyText);
	}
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
	const bool bShowBlocked = IsBlocked();

	NAPanel_Slot->SetFillColor(bShowBlocked == true ? BlockedColor : UnblockedFillColor);
	Txt_Name->SetRenderOpacity(bShowBlocked == true ? BlockedNameOpacity : UnblockedNameOpacity);

	if (Cover_Lock != nullptr)
	{
		Cover_Lock->SetVisibility(bShowBlocked == true ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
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
