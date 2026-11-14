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
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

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
	if (TotalSeconds == DisplayedMatchSeconds)
	{
		return;
	}

	DisplayedMatchSeconds = TotalSeconds;
	MatchTimerText->SetText(FText::FromString(FString::Printf(
		TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60)));
}

void UNAGameHUDWidget::HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	UnbindPlayerForm();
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
		return Panel_Student;
	case EGameHUDActionState::Professor:
		return Panel_Professor;
	case EGameHUDActionState::Animal:
		return Panel_Animal;
	case EGameHUDActionState::Object:
		return Panel_Object;
	default:
		return nullptr;
	}
}
