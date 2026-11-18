// Copyright OneBee Studios. All rights reserved.

#include "UI/NAGameSettingWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Core/NAGameState.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "UI/NAGameSettingRowWidget.h"

void UNAGameSettingWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// WBP에 배치된 Row를 전부 찾아서 클릭 이벤트 연결 (Row를 추가해도 C++ 수정 필요 없음)
	WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		// 잘못 배치된 Row(버튼 없음)는 빼서 SetValue/SetEditable에서 안 터지게
		UNAGameSettingRowWidget* Row = Cast<UNAGameSettingRowWidget>(Widget);
		if (Row && Row->IsValidRow())
		{
			Row->OnChangeRequested.BindUObject(this, &ThisClass::HandleChangeRequested);
			Rows.Add(Row);
		}
	});
}

void UNAGameSettingWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 방장이 값을 바꾸면 (내가 방장이든 클라이언트든) 화면 갱신
	if (UGameEventManager* EventManager = GetGameInstance()->GetSubsystem<UGameEventManager>())
	{
		EventManager->OnEditableDataUpdated.AddUObject(this, &ThisClass::Refresh);
	}

	// 처음 열 때 현재 값 표시
	if (const ANAGameState* GameState = GetWorld()->GetGameState<ANAGameState>())
	{
		Refresh(GameState->GetEditableData());
	}
}

void UNAGameSettingWidget::NativeDestruct()
{
	if (UGameEventManager* EventManager = GetGameInstance()->GetSubsystem<UGameEventManager>())
	{
		EventManager->OnEditableDataUpdated.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UNAGameSettingWidget::SetEditable(bool bEditable)
{
	for (UNAGameSettingRowWidget* Row : Rows)
	{
		Row->SetEditable(bEditable);
	}
}

void UNAGameSettingWidget::Refresh(const FNAEditableData& Data)
{
	for (UNAGameSettingRowWidget* Row : Rows)
	{
		Row->SetValue(GetSettingValue(Data, Row->GetSettingType()));
	}
}

void UNAGameSettingWidget::HandleChangeRequested(EGameSettingType Type, float Delta)
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	ANAGameState* GameState = GetWorld()->GetGameState<ANAGameState>();

	// 설정은 서버(방장)만 바꿀 수 있음
	if (GameSettingManager == nullptr || GameState == nullptr || GameState->HasAuthority() == false)
	{
		return;
	}

	// 범위 검증 실패하면 아무것도 안 함
	const float NewValue = GetSettingValue(GameSettingManager->GetEditableData(), Type) + Delta;
	if (ApplySetting(GameSettingManager, Type, NewValue) == false)
	{
		return;
	}

	// 복제 → 모든 클라이언트의 OnRep → 이벤트 → Refresh
	GameState->SetEditableData(GameSettingManager->GetEditableData());
}

float UNAGameSettingWidget::GetSettingValue(const FNAEditableData& Data, EGameSettingType Type)
{
	switch (Type)
	{
	case EGameSettingType::TargetProfessorCount: return Data.TargetProfessorCount;
	case EGameSettingType::MinPassScore:         return Data.MinPassScore;
	case EGameSettingType::PreparationDuration:  return Data.PreparationDuration;
	case EGameSettingType::PlayDuration:         return Data.PlayDuration;
	default:                                     return 0.f;
	}
}

bool UNAGameSettingWidget::ApplySetting(UGameSettingManager* GameSettingManager, EGameSettingType Type, float NewValue)
{
	switch (Type)
	{
	case EGameSettingType::TargetProfessorCount: return GameSettingManager->SetTargetProfessorCount(FMath::RoundToInt(NewValue));
	case EGameSettingType::MinPassScore:         return GameSettingManager->SetMinPassScore(FMath::RoundToInt(NewValue));
	case EGameSettingType::PreparationDuration:  return GameSettingManager->SetPreparationDuration(NewValue);
	case EGameSettingType::PlayDuration:         return GameSettingManager->SetPlayDuration(NewValue);
	default:                                     return false;
	}
}
