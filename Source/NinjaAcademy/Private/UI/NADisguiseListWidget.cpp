// Copyright OneBee Studios. All rights reserved.

#include "UI/NADisguiseListWidget.h"

#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "Disguise/DataAsset/DisguisePointRow.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Manager/GameEventManager.h"
#include "UI/Common/NAProgressBar.h"
#include "UI/NADisguiseListRowWidget.h"

void UNADisguiseListWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	DefaultStudentScoreColor = Txt_StudentScore->GetColorAndOpacity();
	if (Txt_PassRemaining)
	{
		DefaultPassRemainingColor = Txt_PassRemaining->GetColorAndOpacity();
	}
}

void UNADisguiseListWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 목록을 보는 동안 내 점수나 합격 점수가 바뀌면 다시 그린다
	UGameInstance* GameInstance = GetGameInstance();
	if (UGameEventManager* Events = GameInstance ? GameInstance->GetSubsystem<UGameEventManager>() : nullptr)
	{
		Events->OnPlayerStudentScoreUpdated.AddWeakLambda(this, [this](const ANAPlayerState* PlayerState, int32)
		{
			if (PlayerState && PlayerState == GetOwningPlayerState())
			{
				RefreshDisguiseList();
			}
		});
		// 변신 대상별 점수는 학생 점수와 따로 복제되므로 따로 구독한다.
		Events->OnPlayerDisguisePointsUpdated.AddWeakLambda(this, [this](const ANAPlayerState* PlayerState)
		{
			if (PlayerState && PlayerState == GetOwningPlayerState())
			{
				RefreshDisguiseList();
			}
		});
		Events->OnMinPassScoreUpdated.AddWeakLambda(this, [this](int32)
		{
			RefreshDisguiseList();
		});
	}

	RefreshDisguiseList();
}

void UNADisguiseListWidget::NativeDestruct()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (UGameEventManager* Events = GameInstance ? GameInstance->GetSubsystem<UGameEventManager>() : nullptr)
	{
		Events->OnPlayerStudentScoreUpdated.RemoveAll(this);
		Events->OnPlayerDisguisePointsUpdated.RemoveAll(this);
		Events->OnMinPassScoreUpdated.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UNADisguiseListWidget::RefreshDisguiseList()
{
	int32 StudentScore;
	TArray<FDisguiseListEntry> Entries;
	GetDisguiseList(StudentScore, Entries);

	RefreshScore(StudentScore);

	VB_ObjectRows->ClearChildren();
	VB_AnimalRows->ClearChildren();

	if (!RowWidgetClass)
	{
		return;
	}

	for (const FDisguiseListEntry& Entry : Entries)
	{
		if (UNADisguiseListRowWidget* Row = CreateWidget<UNADisguiseListRowWidget>(this, RowWidgetClass))
		{
			Row->SetRowData(Entry);
			UVerticalBox* TargetRows = Entry.bIsAnimal ? VB_AnimalRows : VB_ObjectRows;
			TargetRows->AddChildToVerticalBox(Row);
		}
	}
}

void UNADisguiseListWidget::RefreshScore(int32 StudentScore)
{
	const UWorld* World = GetWorld();
	const ANAGameState* NAGameState = World ? World->GetGameState<ANAGameState>() : nullptr;
	const int32 MinPassScore = NAGameState ? NAGameState->GetMinPassScore() : 0;
	const bool bPassed = StudentScore >= MinPassScore;

	Txt_StudentScore->SetText(FText::AsNumber(StudentScore));
	Txt_StudentScore->SetColorAndOpacity(bPassed ? FSlateColor(PassedScoreColor) : DefaultStudentScoreColor);

	if (Txt_PassScore)
	{
		Txt_PassScore->SetText(FText::Format(PassScoreFormat, FText::AsNumber(MinPassScore)));
	}

	if (Txt_PassRemaining)
	{
		Txt_PassRemaining->SetText(bPassed
			? PassedText
			: FText::Format(PassRemainingFormat, FText::AsNumber(MinPassScore - StudentScore)));
		Txt_PassRemaining->SetColorAndOpacity(bPassed ? FSlateColor(PassedRemainingColor) : DefaultPassRemainingColor);
	}

	// 합격하면 1(꽉 참)이 되어 NAProgressBar가 완료 색으로 바꾼다 (0~1 범위는 SetPercent가 맞춘다)
	if (NAPB_PassScore)
	{
		const float Percent = MinPassScore > 0
			? static_cast<float>(StudentScore) / MinPassScore
			: 1.0f;
		NAPB_PassScore->SetPercent(Percent);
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
		Entry.MaxScore = PointRow->Point;
		Entry.EarnedScore = DisguisePoints.FindRef(Asset->DisguiseID);
		Entry.bIsAnimal = Asset->IsA<UDisguiseAnimalDataAsset>();
		Entry.bCompleted = DisguisePoints.Contains(Asset->DisguiseID) && Entry.EarnedScore >= Entry.MaxScore;
	}
}
