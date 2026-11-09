// Copyright OneBee Studios. All rights reserved.

#include "UI/NADisguiseListWidget.h"

#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/NAPlayerState.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "Disguise/DataAsset/DisguisePointRow.h"
#include "Engine/DataTable.h"
#include "UI/NADisguiseListRowWidget.h"

void UNADisguiseListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshDisguiseList();
}

void UNADisguiseListWidget::RefreshDisguiseList()
{
	UTextBlock* ScoreText = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_StudentScore")));
	UVerticalBox* ObjectRows = Cast<UVerticalBox>(GetWidgetFromName(TEXT("VB_ObjectRows")));
	UVerticalBox* AnimalRows = Cast<UVerticalBox>(GetWidgetFromName(TEXT("VB_AnimalRows")));
	if (!ScoreText || !ObjectRows || !AnimalRows)
	{
		return;
	}

	int32 StudentScore;
	TArray<FDisguiseListEntry> Entries;
	GetDisguiseList(StudentScore, Entries);
	ScoreText->SetText(FText::AsNumber(StudentScore));
	ObjectRows->ClearChildren();
	AnimalRows->ClearChildren();

	UClass* RowClass = RowWidgetClass.LoadSynchronous();
	if (!RowClass)
	{
		return;
	}

	for (const FDisguiseListEntry& Entry : Entries)
	{
		if (UNADisguiseListRowWidget* Row = CreateWidget<UNADisguiseListRowWidget>(this, RowClass))
		{
			Row->SetRowData(Entry);
			UVerticalBox* TargetRows = Entry.bIsAnimal ? AnimalRows : ObjectRows;
			TargetRows->AddChildToVerticalBox(Row);
		}
	}
}

void UNADisguiseListWidget::GetDisguiseList(
	int32& OutStudentScore, TArray<FDisguiseListEntry>& OutEntries) const
{
	OutStudentScore = 0;
	OutEntries.Reset();

	const AStudentCharacter* Student = Cast<AStudentCharacter>(GetOwningPlayerPawn());
	const ANAPlayerState* PlayerState = Student ? Student->GetPlayerState<ANAPlayerState>() : nullptr;
	if (!PlayerState)
	{
		return;
	}

	OutStudentScore = PlayerState->GetStudentScore();
	const UDisguiseComponent* Disguise = Student->GetDisguiseComponent();
	const UDataTable* PointTable = Disguise ? Disguise->GetDisguiseDataTable() : nullptr;
	if (!PointTable)
	{
		return;
	}

	const TMap<FName, int32> DisguisePoints = PlayerState->GetDisguisePoints();
	OutEntries.Reserve(DisguiseEntries.Num());
	for (const UDisguiseDataAsset* Asset : DisguiseEntries)
	{
		if (!Asset || Asset->DisguiseID.IsNone())
		{
			continue;
		}

		const FDisguisePointRow* PointRow = PointTable->FindRow<FDisguisePointRow>(
			Asset->DisguiseID, TEXT("Disguise list"), false);
		if (!PointRow)
		{
			continue;
		}

		FDisguiseListEntry& Entry = OutEntries.AddDefaulted_GetRef();
		Entry.DisplayName = Asset->DisplayName.IsEmpty() ? FText::FromName(Asset->DisguiseID) : Asset->DisplayName;
		Entry.Point = PointRow->Point;
		Entry.bIsAnimal = Asset->IsA<UDisguiseAnimalDataAsset>();
		Entry.bCompleted = DisguisePoints.Contains(Asset->DisguiseID);
	}
}
