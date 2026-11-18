// Copyright OneBee Studios. All rights reserved.

#include "UI/NAGameHUDWidget.h"

#include "TimerManager.h"

#include "AI/NAAnimalBase.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Core/NAGameState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Manager/GameEventManager.h"
#include "UI/Common/NAPanel.h"

void UNAGameHUDWidget::SetActionState(EGameHUDActionState ActionState)
{
	if (WS_ActionPanels)
	{
		// 상태에 맞는 행동 패널을 지정
		if (UWidget* Panel = GetActionPanel(ActionState))
		{
			WS_ActionPanels->SetActiveWidget(Panel);
		}
	}
}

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

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::HandlePossessedPawnChanged);
		HandlePossessedPawnChanged(nullptr, PlayerController->GetPawn());
	}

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
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::HandlePossessedPawnChanged);
	}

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

	UnbindPlayerForm();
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

	double EndServerTime;
	switch (GameState->GetGamePhase())
	{
	case EGamePhase::Preparation:
		EndServerTime = GameState->GetPreparationEndServerTime();
		break;
	case EGamePhase::Play:
		EndServerTime = GameState->GetPlayEndServerTime();
		break;
	default:
		return;
	}

	const double RemainingTime = EndServerTime > 0.0 ? EndServerTime - GameState->GetServerWorldTimeSeconds() : 0.0;
	const int32 TotalSeconds = FMath::CeilToInt(FMath::Max(0.0, RemainingTime));

	// 단계와 남은 시간으로 표시 상태 결정 (준비 / 시험 중 / 마지막)
	EGameHUDTimerState TimerState = EGameHUDTimerState::Preparation;
	if (GameState->GetGamePhase() == EGamePhase::Play)
	{
		TimerState = TotalSeconds < LastSecondsThreshold
						 ? EGameHUDTimerState::LastSeconds
						 : EGameHUDTimerState::Play;
	}
	ApplyTimerState(TimerState);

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

void UNAGameHUDWidget::HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	UnbindPlayerForm();

	// 관전 등으로 조종하는 Pawn이 없으면 행동 패널을 숨김
	SetActionPanelsVisible(NewPawn != nullptr);

	if (!NewPawn)
	{
		return;
	}

	if (NewPawn->IsA<AProfessorCharacter>())
	{
		SetActionState(EGameHUDActionState::Professor);
	}
	else if (const AStudentCharacter* Student = Cast<AStudentCharacter>(NewPawn))
	{
		if (UDisguiseComponent* Disguise = Student->GetDisguiseComponent())
		{
			ObservedDisguiseComponent = Disguise;
			Disguise->OnPlayerFormChanged.AddUObject(this, &ThisClass::HandlePlayerFormChanged);
			HandlePlayerFormChanged(Disguise->GetPlayerForm());
		}
		else
		{
			SetActionState(EGameHUDActionState::Student);
		}
	}
	else if (NewPawn->IsA<ANAAnimalBase>())
	{
		SetActionState(EGameHUDActionState::Animal);
	}
}

void UNAGameHUDWidget::HandlePlayerFormChanged(EPlayerFormType Form)
{
	switch (Form)
	{
	case EPlayerFormType::Animal:
		SetActionState(EGameHUDActionState::Animal);
		break;
	case EPlayerFormType::Object:
		SetActionState(EGameHUDActionState::Object);
		break;
	case EPlayerFormType::Student:
		SetActionState(EGameHUDActionState::Student);
		break;
	default:
		break;
	}
}

void UNAGameHUDWidget::UnbindPlayerForm()
{
	if (UDisguiseComponent* Disguise = ObservedDisguiseComponent.Get())
	{
		Disguise->OnPlayerFormChanged.RemoveAll(this);
	}
	ObservedDisguiseComponent.Reset();
}

UWidget* UNAGameHUDWidget::GetActionPanel(EGameHUDActionState ActionState) const
{
	switch (ActionState)
	{
	case EGameHUDActionState::Student:
		return ActionPanel_Student;
	case EGameHUDActionState::Professor:
		return ActionPanel_Professor;
	case EGameHUDActionState::Animal:
		return ActionPanel_Animal;
	case EGameHUDActionState::Object:
		return ActionPanel_Object;
	default:
		return nullptr;
	}
}

void UNAGameHUDWidget::SetActionPanelsVisible(bool bVisible)
{
	if (WS_ActionPanels)
	{
		WS_ActionPanels->SetVisibility(bVisible
										   ? ESlateVisibility::Visible
										   : ESlateVisibility::Hidden);
	}
}
