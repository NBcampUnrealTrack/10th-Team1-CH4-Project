// Copyright OneBee Studios. All rights reserved.

#include "UI/NAResultWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/NAGameState.h"
#include "UI/Common/NAPanel.h"
#include "UI/NAResultProfessorRowWidget.h"
#include "UI/NAResultStudentRowWidget.h"

namespace
{
void SetOptionalText(UTextBlock* TextBlock, const FText& Text)
{
	if (TextBlock)
	{
		TextBlock->SetText(Text);
	}
}
} // namespace

void UNAResultWidget::SetResults(bool bProfessorWon, const TArray<FNAStudentResult>& Students,
								 const TArray<FNAProfessorResult>& Professors)
{
	const UWorld* World = GetWorld();
	const ANAGameState* NAGameState = World ? World->GetGameState<ANAGameState>() : nullptr;
	const int32 MinPassScore = NAGameState ? NAGameState->GetMinPassScore() : 0;

	int32 PassedCount = 0;
	for (const FNAStudentResult& Student : Students)
	{
		if (Student.Outcome == ENAStudentOutcome::Passed)
		{
			++PassedCount;
		}
	}

	RefreshMyResult(bProfessorWon, MinPassScore, PassedCount, Students, Professors);
	RefreshTeamResult(bProfessorWon, PassedCount);
	RefreshStudentRows(MinPassScore, Students);
	RefreshProfessorRows(Professors);
}

void UNAResultWidget::RefreshMyResult(bool bProfessorWon, int32 MinPassScore, int32 PassedCount,
									  const TArray<FNAStudentResult>& Students, const TArray<FNAProfessorResult>& Professors)
{
	const FNAStudentResult* MyStudent = Students.FindByPredicate(
		[](const FNAStudentResult& Result)
		{ return Result.bIsLocalPlayer; });
	const FNAProfessorResult* MyProfessor = Professors.FindByPredicate(
		[](const FNAProfessorResult& Result)
		{ return Result.bIsLocalPlayer; });

	// 관전자처럼 결과 목록에 없는 플레이어는 카드를 숨긴다
	if (NAPanel_MyResult)
	{
		NAPanel_MyResult->SetVisibility(MyStudent || MyProfessor
											? ESlateVisibility::SelfHitTestInvisible
											: ESlateVisibility::Collapsed);
	}
	if (!MyStudent && !MyProfessor)
	{
		return;
	}

	bool bWon = false;
	FText Role;
	FText Name;
	FText MainValue;
	FText SubValue;
	FText Reason;
	FText Stamp;
	FLinearColor StampColor = WinStampColor;

	if (MyStudent)
	{
		Role = StudentRoleText;
		Name = MyStudent->Nickname;
		MainValue = FText::Format(StudentScoreFormat, FText::AsNumber(MyStudent->Score));
		SubValue = FText::Format(PassScoreFormat, FText::AsNumber(MinPassScore));

		switch (MyStudent->Outcome)
		{
		case ENAStudentOutcome::Passed:
			bWon = true;
			Reason = PassedReason;
			Stamp = PassedStampText;
			StampColor = WinStampColor;
			break;
		case ENAStudentOutcome::LowScore:
			Reason = FText::Format(LowScoreReasonFormat, FText::AsNumber(FMath::Max(0, MinPassScore - MyStudent->Score)));
			Stamp = LowScoreStampText;
			StampColor = LowScoreStampColor;
			break;
		case ENAStudentOutcome::Caught:
			Reason = CaughtReason;
			Stamp = CaughtStampText;
			StampColor = CaughtStampColor;
			break;
		}
	}
	else
	{
		// 교수는 팀 결과를 공유하므로 승패는 bProfessorWon을 따른다
		int32 TeamSubduedCount = 0;
		for (const FNAProfessorResult& Professor : Professors)
		{
			TeamSubduedCount += Professor.SubduedCount;
		}

		bWon = bProfessorWon;
		Role = ProfessorRoleText;
		Name = MyProfessor->Nickname;
		MainValue = FText::Format(ProfessorSubduedFormat, FText::AsNumber(MyProfessor->SubduedCount));
		SubValue = FText::Format(TeamSubduedFormat, FText::AsNumber(TeamSubduedCount));
		Reason = bProfessorWon ? ProfessorWonReason : FText::Format(ProfessorLostReasonFormat, FText::AsNumber(PassedCount));
		Stamp = bProfessorWon ? ProfessorWonStampText : ProfessorLostStampText;
		StampColor = bProfessorWon ? WinStampColor : ProfessorLostStampColor;
	}

	if (NAPanel_MyResult)
	{
		NAPanel_MyResult->SetFillColor(bWon ? WinCardColor : LoseCardColor);
	}

	SetOptionalText(Txt_MyRole, Role);
	SetOptionalText(Txt_MyName, Name);
	SetOptionalText(Txt_MyMainValue, MainValue);
	SetOptionalText(Txt_MySubValue, SubValue);
	SetOptionalText(Txt_MyReason, Reason);
	SetOptionalText(Txt_Stamp, Stamp);

	if (Txt_Stamp)
	{
		Txt_Stamp->SetColorAndOpacity(FSlateColor(StampColor));
	}
	if (NAPanel_Stamp)
	{
		NAPanel_Stamp->SetOutlineColor(StampColor);
	}
}

void UNAResultWidget::RefreshTeamResult(bool bProfessorWon, int32 PassedCount)
{
	SetOptionalText(Txt_TeamResult, bProfessorWon
										? ProfessorTeamWonText
										: FText::Format(StudentTeamWonFormat, FText::AsNumber(PassedCount)));

	if (NAPanel_TeamResult)
	{
		NAPanel_TeamResult->SetFillColor(bProfessorWon ? ProfessorTeamWonColor : StudentTeamWonColor);
	}

	if (Img_ResultScene)
	{
		const FSlateBrush& SceneBrush = bProfessorWon ? ProfessorTeamWonSceneBrush : StudentTeamWonSceneBrush;

		if (SceneBrush.GetResourceObject())
		{
			Img_ResultScene->SetBrush(SceneBrush);
		}
	}
}

void UNAResultWidget::RefreshStudentRows(int32 MinPassScore, const TArray<FNAStudentResult>& Students)
{
	SetOptionalText(Txt_PassLine, FText::Format(PassLineFormat, FText::AsNumber(MinPassScore)));

	VB_StudentRows->ClearChildren();
	if (!StudentRowClass)
	{
		return;
	}

	int32 Rank = 0;
	for (const FNAStudentResult& Student : Students)
	{
		// 적발된 학생은 순위에서 빠진다 (0 = 순위 없음)
		const int32 RowRank = Student.Outcome == ENAStudentOutcome::Caught ? 0 : ++Rank;

		if (UNAResultStudentRowWidget* Row = CreateWidget<UNAResultStudentRowWidget>(this, StudentRowClass))
		{
			Row->SetRowData(RowRank, Student);
			VB_StudentRows->AddChildToVerticalBox(Row);
		}
	}
}

void UNAResultWidget::RefreshProfessorRows(const TArray<FNAProfessorResult>& Professors)
{
	VB_ProfessorRows->ClearChildren();
	if (!ProfessorRowClass)
	{
		return;
	}

	for (const FNAProfessorResult& Professor : Professors)
	{
		if (UNAResultProfessorRowWidget* Row = CreateWidget<UNAResultProfessorRowWidget>(this, ProfessorRowClass))
		{
			Row->SetRowData(Professor);
			VB_ProfessorRows->AddChildToVerticalBox(Row);
		}
	}
}
