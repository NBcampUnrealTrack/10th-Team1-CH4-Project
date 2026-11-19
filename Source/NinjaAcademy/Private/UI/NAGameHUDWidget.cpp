// Copyright OneBee Studios. All rights reserved.

#include "UI/NAGameHUDWidget.h"

#include "TimerManager.h"

#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Core/NAGameState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Manager/GameEventManager.h"
#include "UI/Common/NAPanel.h"

void UNAGameHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	MatchTimerText = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MatchTimer")));

	DisplayedMatchSeconds = INDEX_NONE;
	DisplayedTimerState = EGameHUDTimerState::None;
	if (UWorld* World = GetWorld(); World && MatchTimerText)
	{
		World->GetTimerManager().SetTimer(
			MatchTimerRefreshHandle, this, &ThisClass::RefreshMatchTimer, 0.1f, true);
	}

	RefreshMatchTimer();

	// 인원 수 변경 이벤트 구독
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnPlayerRoleCountUpdated.AddUObject(this, &ThisClass::HandlePlayerRoleCountUpdated);
			Events->OnAliveStudentCountUpdated.AddUObject(this, &ThisClass::HandleAliveStudentCountUpdated);
		}
	}

	// HUD가 먼저 생성된 경우 GameState 설정 시 초기 표시
	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.AddUObject(this, &ThisClass::HandleGameStateSet);

		HandleGameStateSet(World->GetGameState());
	}
}

void UNAGameHUDWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MatchTimerRefreshHandle);
		World->GameStateSetEvent.RemoveAll(this);
	}

	// 인원 수 변경 이벤트 구독 해제
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnPlayerRoleCountUpdated.RemoveAll(this);
			Events->OnAliveStudentCountUpdated.RemoveAll(this);
		}
	}

	Super::NativeDestruct();
}

void UNAGameHUDWidget::RefreshMatchTimer()
{
	const UWorld* World = GetWorld();
	const ANAGameState* GameState = World ? World->GetGameState<ANAGameState>() : nullptr;
	if (!GameState || !MatchTimerText)
	{
		return;
	}

	const EGamePhase GamePhase = GameState->GetGamePhase();

	double EndServerTime = 0.0;
	switch (GamePhase)
	{
	case EGamePhase::Preparation:
		EndServerTime = GameState->GetPreparationEndServerTime();
		break;
	case EGamePhase::Play:
		EndServerTime = GameState->GetPlayEndServerTime();
		break;
	case EGamePhase::Finished:
		EndServerTime = GameState->GetPlayEndServerTime();
		break;
	default:
		return;
	}

	// Finished 단계에서는 게임이 끝난 시점의 남은 시간을 한 번만 표시하고 갱신을 멈춘다.
	if (GamePhase == EGamePhase::Finished)
	{
		if (UWorld* TimerWorld = GetWorld())
		{
			TimerWorld->GetTimerManager().ClearTimer(MatchTimerRefreshHandle);
		}

		// 플레이 단계 전에 끝났으면 표시 중인 시간을 그대로 둔다.
		if (EndServerTime <= 0.0)
		{
			return;
		}
	}

	const double RemainingTime = EndServerTime > 0.0
									 ? EndServerTime - GameState->GetServerWorldTimeSeconds()
									 : 0.0;

	// 진행 중에는 올림으로 표시하고, Finished 단계에서는 내림으로 표시
	// 시간 만료 이벤트가 발생해도 남은 시간은 측정 값이라 0이 아닐 수 있어 0으로 조정
	const int32 TotalSeconds = GamePhase == EGamePhase::Finished
								   ? FMath::FloorToInt(FMath::Max(0.0, RemainingTime))
								   : FMath::CeilToInt(FMath::Max(0.0, RemainingTime));

	// 단계와 남은 시간으로 표시 상태 결정 (준비 / 시험 중 / 마지막)
	// Finished 단계에서는 종료 직전의 표시 상태를 유지
	if (GamePhase != EGamePhase::Finished)
	{
		EGameHUDTimerState TimerState = EGameHUDTimerState::Preparation;
		if (GamePhase == EGamePhase::Play)
		{
			TimerState = TotalSeconds < LastSecondsThreshold
							 ? EGameHUDTimerState::LastSeconds
							 : EGameHUDTimerState::Play;
		}
		ApplyTimerState(TimerState);
	}

	if (TotalSeconds == DisplayedMatchSeconds)
	{
		return;
	}

	DisplayedMatchSeconds = TotalSeconds;
	MatchTimerText->SetText(FText::FromString(FString::Printf(
		TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60)));
}

void UNAGameHUDWidget::ApplyTimerState(EGameHUDTimerState TimerState)
{
	if (TimerState == DisplayedTimerState)
	{
		return;
	}

	DisplayedTimerState = TimerState;

	// 시간 패널 바탕색
	if (NAPanel_MatchTimer)
	{
		switch (TimerState)
		{
		case EGameHUDTimerState::Preparation:
			NAPanel_MatchTimer->SetFillColor(PreparationTimerColor);
			break;
		case EGameHUDTimerState::Play:
			NAPanel_MatchTimer->SetFillColor(PlayTimerColor);
			break;
		case EGameHUDTimerState::LastSeconds:
			NAPanel_MatchTimer->SetFillColor(LastSecondsTimerColor);
			break;
		default:
			break;
		}
	}

	// 시간 패널 위 단계 패널
	if (WS_TimerPanels)
	{
		if (UWidget* TimerPanel = GetTimerPanel(TimerState))
		{
			WS_TimerPanels->SetActiveWidget(TimerPanel);
		}
	}
}

UWidget* UNAGameHUDWidget::GetTimerPanel(EGameHUDTimerState TimerState) const
{
	switch (TimerState)
	{
	case EGameHUDTimerState::Preparation:
		return TimerPanel_Preparation;
	case EGameHUDTimerState::Play:
		return TimerPanel_Play;
	case EGameHUDTimerState::LastSeconds:
		return TimerPanel_LastSeconds;
	default:
		return nullptr;
	}
}

void UNAGameHUDWidget::HandleGameStateSet(AGameStateBase* GameState)
{
	const ANAGameState* NAGameState = Cast<ANAGameState>(GameState);
	if (NAGameState == nullptr)
	{
		return;
	}

	// 직접 반영
	HandlePlayerRoleCountUpdated(ERoleType::Student, NAGameState->GetStudentCount());
	HandlePlayerRoleCountUpdated(ERoleType::Professor, NAGameState->GetProfessorCount());
	HandleAliveStudentCountUpdated(NAGameState->GetAliveStudentCount());
}

void UNAGameHUDWidget::HandlePlayerRoleCountUpdated(ERoleType RoleType, int32 NewCount)
{
	switch (RoleType)
	{
	case ERoleType::Student:
		if (Txt_TotalStudentCount)
		{
			Txt_TotalStudentCount->SetText(FText::AsNumber(NewCount));
		}
		break;
	case ERoleType::Professor:
		if (Txt_ProfessorCount)
		{
			Txt_ProfessorCount->SetText(FText::AsNumber(NewCount));
		}
		break;
	default:
		break;
	}
}

void UNAGameHUDWidget::HandleAliveStudentCountUpdated(int32 NewAliveStudentCount)
{
	if (Txt_AliveStudentCount)
	{
		Txt_AliveStudentCount->SetText(FText::AsNumber(NewAliveStudentCount));
	}
}
