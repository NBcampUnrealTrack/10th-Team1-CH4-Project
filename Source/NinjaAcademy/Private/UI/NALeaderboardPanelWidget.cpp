// Copyright OneBee Studios. All rights reserved.

#include "UI/NALeaderboardPanelWidget.h"

#include "Components/VerticalBox.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Manager/GameEventManager.h"
#include "TimerManager.h"
#include "UI/NALeaderboardRowWidget.h"

void UNALeaderboardPanelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();
	}

	if (UGameEventManager* Events = GameEventManager.Get())
	{
		const auto QueueRefreshOnChange = [this](auto&&...) { QueueRefresh(); };
		Events->OnPlayerStudentScoreUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnPlayerNicknameUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnPlayerRoleTypeUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnPlayerAliveStateUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnCurrentPlayerCountUpdated.AddWeakLambda(this, QueueRefreshOnChange);
	}

	RefreshRows();
}

void UNALeaderboardPanelWidget::NativeDestruct()
{
	if (UGameEventManager* Events = GameEventManager.Get())
	{
		Events->OnPlayerStudentScoreUpdated.RemoveAll(this);
		Events->OnPlayerNicknameUpdated.RemoveAll(this);
		Events->OnPlayerRoleTypeUpdated.RemoveAll(this);
		Events->OnPlayerAliveStateUpdated.RemoveAll(this);
		Events->OnCurrentPlayerCountUpdated.RemoveAll(this);
	}
	GameEventManager.Reset();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	RefreshTimer.Invalidate();

	Super::NativeDestruct();
}

void UNALeaderboardPanelWidget::QueueRefresh()
{
	if (UWorld* World = GetWorld(); World && !RefreshTimer.IsValid())
	{
		// 참가자 수 이벤트가 PlayerArray 갱신보다 먼저 발생할 수 있습니다.
		RefreshTimer = World->GetTimerManager().SetTimerForNextTick(this, &ThisClass::RefreshRows);
	}
}

void UNALeaderboardPanelWidget::RefreshRows()
{
	RefreshTimer.Invalidate();
	VB_Rows->ClearChildren();

	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!GameState || !RowWidgetClass)
	{
		return;
	}

	TArray<const ANAPlayerState*> Students;
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		const ANAPlayerState* Student = Cast<ANAPlayerState>(PlayerState);
		if (IsValid(Student) && Student->GetRoleType() == ERoleType::Student)
		{
			Students.Add(Student);
		}
	}

	Students.Sort([](const ANAPlayerState& Left, const ANAPlayerState& Right)
	{
		if (Left.IsAlive() != Right.IsAlive())
		{
			return Left.IsAlive();
		}
		if (Left.GetStudentScore() != Right.GetStudentScore())
		{
			return Left.GetStudentScore() > Right.GetStudentScore();
		}
		return Left.GetPlayerId() < Right.GetPlayerId();
	});

	const APlayerState* LocalPlayerState = GetOwningPlayerState();
	for (int32 Index = 0; Index < Students.Num(); ++Index)
	{
		const ANAPlayerState* Student = Students[Index];

		if (UNALeaderboardRowWidget* Row = CreateWidget<UNALeaderboardRowWidget>(this, RowWidgetClass))
		{
			Row->SetRowData(Index + 1, Student->GetNickname(), Student->GetStudentScore(),
				Student == LocalPlayerState, Student->IsAlive());
			VB_Rows->AddChildToVerticalBox(Row);
		}
	}
}
