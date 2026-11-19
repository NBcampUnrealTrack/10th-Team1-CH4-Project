// Copyright OneBee Studios. All rights reserved.

#include "UI/NAResultGrade.h"

#include "UI/NAResultWidget.h"

namespace
{
// 합격한 학생의 점수가 높은 순서대로 주는 성적. 추가 합격 학생은 마지막 성적(최소 합격 성적)을 받음.
constexpr ENAStudentGrade PassedGradeOrder[] = {
	ENAStudentGrade::APlus,
	ENAStudentGrade::A,
	ENAStudentGrade::BPlus,
	ENAStudentGrade::B,
	ENAStudentGrade::CPlus,
	ENAStudentGrade::C,
	ENAStudentGrade::DPlus,
	ENAStudentGrade::D,
};

FNAGradeStyle MakeGradeStyle(const FText& Text, const FColor& Color)
{
	FNAGradeStyle Style;
	Style.Text = Text;
	Style.Color = FLinearColor::FromSRGBColor(Color);
	return Style;
}
} // namespace

void NAResultGrade::AssignStudentGrades(TArray<FNAStudentResult>& Students)
{
	TArray<FNAStudentResult*> RankedStudents;
	for (FNAStudentResult& Student : Students)
	{
		if (Student.Outcome == ENAStudentOutcome::Passed)
		{
			RankedStudents.Add(&Student);
		}
		else
		{
			Student.Grade = ENAStudentGrade::F;
		}
	}

	// 합격자는 점수가 높은 순서대로 성적을 하나씩 받는다. 점수가 같으면 받은 목록 순서(결과 화면 순위)를 따른다.
	RankedStudents.StableSort(
		[](const FNAStudentResult& Left, const FNAStudentResult& Right)
		{
			return Left.Score > Right.Score;
		});

	const int32 LastGradeIndex = UE_ARRAY_COUNT(PassedGradeOrder) - 1;
	for (int32 Index = 0; Index < RankedStudents.Num(); ++Index)
	{
		RankedStudents[Index]->Grade = PassedGradeOrder[FMath::Min(Index, LastGradeIndex)];
	}
}

namespace
{
const FColor GradeAColor(0x2E, 0x6F, 0xD8);
const FColor GradeBColor(0x2E, 0x8B, 0x3A);
const FColor GradeCColor(0x8A, 0x56, 0x32);
const FColor GradeDColor(0x6B, 0x6B, 0x6B);
const FColor GradeFColor(0xC2, 0x41, 0x2D);
} // namespace

const TMap<ENAStudentGrade, FNAGradeStyle> NAResultGrade::DefaultGradeStyles = {
	{ENAStudentGrade::APlus, MakeGradeStyle(INVTEXT("A+"), GradeAColor)},
	{ENAStudentGrade::A, MakeGradeStyle(INVTEXT("A"), GradeAColor)},
	{ENAStudentGrade::BPlus, MakeGradeStyle(INVTEXT("B+"), GradeBColor)},
	{ENAStudentGrade::B, MakeGradeStyle(INVTEXT("B"), GradeBColor)},
	{ENAStudentGrade::CPlus, MakeGradeStyle(INVTEXT("C+"), GradeCColor)},
	{ENAStudentGrade::C, MakeGradeStyle(INVTEXT("C"), GradeCColor)},
	{ENAStudentGrade::DPlus, MakeGradeStyle(INVTEXT("D+"), GradeDColor)},
	{ENAStudentGrade::D, MakeGradeStyle(INVTEXT("D"), GradeDColor)},
	{ENAStudentGrade::F, MakeGradeStyle(INVTEXT("F"), GradeFColor)},
};
