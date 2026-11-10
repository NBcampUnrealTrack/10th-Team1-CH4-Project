// Copyright OneBee Studios. All rights reserved.


#include "UI/NAResultWidget.h"

#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
void SetCardText(UUserWidget* Card, FName Name, const FText& Value)
{
	if (UTextBlock* Text = Cast<UTextBlock>(Card->GetWidgetFromName(Name)))
	{
		Text->SetText(Value);
	}
}
}

void UNAResultWidget::SetResults(bool bProfessorWon, const TArray<FNAStudentResult>& Students,
	const TArray<FNAProfessorResult>& Professors)
{
	TXT_Winner->SetText(bProfessorWon
		? NSLOCTEXT("ResultScreen", "ProfessorWon", "교수 승리")
		: NSLOCTEXT("ResultScreen", "StudentsWon", "학생 승리"));

	UGP_StudentCards->ClearChildren();
	VB_ProfessorCards->ClearChildren();

	if (UClass* CardClass = StudentCardClass.LoadSynchronous())
	{
		constexpr int32 Columns = 3;
		for (int32 Index = 0; Index < Students.Num(); ++Index)
		{
			if (UUserWidget* Card = CreateWidget<UUserWidget>(this, CardClass))
			{
				const FNAStudentResult& Student = Students[Index];
				SetCardText(Card, TEXT("TXT_StudentName"), Student.Nickname);
				SetCardText(Card, TEXT("TXT_Grade"), Student.Grade);
				SetCardText(Card, TEXT("TXT_Score"), FText::Format(
					NSLOCTEXT("ResultScreen", "Score", "{0}점"), FText::AsNumber(Student.Score)));
				auto* CardSlot = UGP_StudentCards->AddChildToUniformGrid(Card, Index / Columns, Index % Columns);
				CardSlot->SetHorizontalAlignment(HAlign_Fill);
				CardSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}
	}

	if (UClass* CardClass = ProfessorCardClass.LoadSynchronous())
	{
		for (const FNAProfessorResult& Professor : Professors)
		{
			if (UUserWidget* Card = CreateWidget<UUserWidget>(this, CardClass))
			{
				SetCardText(Card, TEXT("TXT_ProfessorName"), FText::Format(
					NSLOCTEXT("ResultScreen", "ProfessorName", "{0} 교수"), Professor.Nickname));
				SetCardText(Card, TEXT("TXT_SubduedCount"), FText::Format(
					NSLOCTEXT("ResultScreen", "SubduedCount", "{0}명 제압"), FText::AsNumber(Professor.SubduedCount)));
				VB_ProfessorCards->AddChildToVerticalBox(Card)->SetPadding(FMargin(4.f));
			}
		}
	}
}

