// Copyright OneBee Studios. All rights reserved.


#include "UI/NAGameHUDWidget.h"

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

void UNAGameHUDWidget::SetActionState(EGameHUDActionState ActionState)
{
	if (WS_ActionPanels)
	{
		// 상태 열거형과 Designer 패널 순서 대응
		WS_ActionPanels->SetActiveWidgetIndex(static_cast<int32>(ActionState));
	}
}

void UNAGameHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	MatchTimerText = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MatchTimer")));

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			const auto RefreshOnUpdate = [this](auto) { RefreshMatchTimer(); };
			Events->OnGamePhaseUpdated.AddWeakLambda(this, RefreshOnUpdate);
			Events->OnPreparationTimeRemainingUpdated.AddWeakLambda(this, RefreshOnUpdate);
			Events->OnGameTimeRemainingUpdated.AddWeakLambda(this, RefreshOnUpdate);
		}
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

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnGamePhaseUpdated.RemoveAll(this);
			Events->OnPreparationTimeRemainingUpdated.RemoveAll(this);
			Events->OnGameTimeRemainingUpdated.RemoveAll(this);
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

	float RemainingTime;
	switch (GameState->GetGamePhase())
	{
	case EGamePhase::Preparation:
		RemainingTime = GameState->GetPreparationTimeRemaining();
		break;
	case EGamePhase::InProgress:
		RemainingTime = GameState->GetGameTimeRemaining();
		break;
	default:
		return;
	}

	const int32 TotalSeconds = FMath::CeilToInt(FMath::Max(0.f, RemainingTime));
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

