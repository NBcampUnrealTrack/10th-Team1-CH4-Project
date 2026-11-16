// Copyright OneBee Studios. All rights reserved.

#include "UI/NALeaderboardPanelWidget.h"

#include "TimerManager.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Manager/GameEventManager.h"
#include "UI/NALeaderboardPassLineWidget.h"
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
		const auto QueueRefreshOnChange = [this](auto&&...)
		{ QueueRefresh(); };

		Events->OnPlayerStudentScoreUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnPlayerNicknameUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnPlayerRoleTypeUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnPlayerAliveStateUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnCurrentPlayerCountUpdated.AddWeakLambda(this, QueueRefreshOnChange);
		Events->OnMinPassScoreUpdated.AddWeakLambda(this, QueueRefreshOnChange);
	}

	// HUD가 GameState보다 먼저 생성된 경우 GameState가 생기면 다시 갱신
	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.AddWeakLambda(this, [this](AGameStateBase*)
											   { QueueRefresh(); });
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
		Events->OnMinPassScoreUpdated.RemoveAll(this);
	}
	GameEventManager.Reset();

	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.RemoveAll(this);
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

	// 합격 점수
	const ANAGameState* NAGameState = Cast<ANAGameState>(GameState);
	const int32 MinPassScore = NAGameState ? NAGameState->GetMinPassScore() : 0;
	if (Txt_PassScore)
	{
		Txt_PassScore->SetText(FText::Format(NSLOCTEXT("NALeaderboard", "PassScore", "합격 {0}점"), FText::AsNumber(MinPassScore)));
	}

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
		return Left.GetPlayerId() < Right.GetPlayerId(); });

	const APlayerState* LocalPlayerState = GetOwningPlayerState();
	bool bPassLineAdded = false;
	for (int32 Index = 0; Index < Students.Num(); ++Index)
	{
		const ANAPlayerState* Student = Students[Index];

		// 처음으로 합격 기준에 못 미치는 학생 앞에 합격 구분선을 한 번 추가
		const bool bIsPassing = Student->IsAlive() && Student->GetStudentScore() >= MinPassScore;
		if (bPassLineAdded == false &&
			bIsPassing == false)
		{
			AddPassLine(MinPassScore);
			bPassLineAdded = true;
		}

		if (UNALeaderboardRowWidget* Row = CreateWidget<UNALeaderboardRowWidget>(this, RowWidgetClass))
		{
			Row->SetRowData(
				Index + 1,
				Student->GetNickname(),
				Student->GetStudentScore(),
				Student == LocalPlayerState,
				Student->IsAlive());
			VB_Rows->AddChildToVerticalBox(Row);
		}
	}

	// 모두 합격 기준 이상이면 맨 아래에 합격선 표시
	if (bPassLineAdded == false &&
		Students.Num() > 0)
	{
		AddPassLine(MinPassScore);
	}
}

void UNALeaderboardPanelWidget::AddPassLine(int32 MinPassScore)
{
	if (!PassLineWidgetClass)
	{
		return;
	}

	if (!PassLineWidget)
	{
		PassLineWidget = CreateWidget<UNALeaderboardPassLineWidget>(this, PassLineWidgetClass);
	}

	if (PassLineWidget)
	{
		PassLineWidget->SetMinPassScore(MinPassScore);
		VB_Rows->AddChildToVerticalBox(PassLineWidget);
	}
}
