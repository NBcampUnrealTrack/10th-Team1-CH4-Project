// Copyright OneBee Studios. All rights reserved.

#include "UI/NAResultStudentRowWidget.h"

#include "Components/TextBlock.h"
#include "UI/Common/NAPanel.h"

void UNAResultStudentRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	DefaultNicknameColor = Txt_Name->GetColorAndOpacity();
}

void UNAResultStudentRowWidget::SetRowData(int32 Rank, const FNAStudentResult& Result)
{
	Txt_Rank->SetText(Rank > 0
						  ? FText::Format(RankFormat, FText::AsNumber(Rank))
						  : CaughtRankText);
	Txt_Name->SetText(Result.Nickname);
	Txt_Score->SetText(FText::Format(ScoreFormat, FText::AsNumber(Result.Score)));

	ApplyLocalPlayerStyle(Result.bIsLocalPlayer);
	ApplyOutcome(Result.Outcome);
	ApplyLetterGrade(Result.Grade);
	SetRenderOpacity(Result.Outcome == ENAStudentOutcome::Caught ? CaughtOpacity : 1.0f);
}

void UNAResultStudentRowWidget::ApplyLocalPlayerStyle(bool bIsLocalPlayer)
{
	NAPanel_Row->SetFillColor(bIsLocalPlayer ? LocalRowFillColor : DefaultRowFillColor);
	NAPanel_Row->SetOutlineColor(bIsLocalPlayer ? LocalRowOutlineColor : DefaultRowOutlineColor);

	Txt_Name->SetColorAndOpacity(bIsLocalPlayer ? FSlateColor(LocalNicknameColor) : DefaultNicknameColor);

	if (Txt_LocalTag)
	{
		Txt_LocalTag->SetVisibility(bIsLocalPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UNAResultStudentRowWidget::ApplyOutcome(ENAStudentOutcome Outcome)
{
	FText GradeText = LowScoreText;
	FLinearColor GradeColor = LowScoreColor;

	switch (Outcome)
	{
	case ENAStudentOutcome::Passed:
		GradeText = PassedText;
		GradeColor = PassedColor;
		break;
	case ENAStudentOutcome::LowScore:
		GradeText = LowScoreText;
		GradeColor = LowScoreColor;
		break;
	case ENAStudentOutcome::Caught:
		GradeText = CaughtText;
		GradeColor = CaughtColor;
		break;
	}

	Txt_Grade->SetText(GradeText);
	Txt_Grade->SetColorAndOpacity(FSlateColor(GradeColor));

	if (NAPanel_Grade)
	{
		NAPanel_Grade->SetOutlineColor(GradeColor);
	}
}

void UNAResultStudentRowWidget::ApplyLetterGrade(ENAStudentGrade Grade)
{
	if (!Txt_LetterGrade)
	{
		return;
	}

	const FNAGradeStyle* Style = LetterGradeStyles.Find(Grade);
	if (!Style)
	{
		Txt_LetterGrade->SetText(FText::GetEmpty());
		return;
	}

	Txt_LetterGrade->SetText(Style->Text);
	Txt_LetterGrade->SetColorAndOpacity(FSlateColor(Style->Color));
}
