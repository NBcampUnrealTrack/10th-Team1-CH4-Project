// Copyright OneBee Studios. All rights reserved.

#include "UI/NAActionPanelWidget.h"

#include "AI/NAAnimalBase.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Components/WidgetSwitcher.h"
#include "GameFramework/PlayerController.h"

void UNAActionPanelWidget::SetActionState(EActionPanelState ActionState)
{
	if (WS_ActionPanels)
	{
		// 상태에 맞는 행동 패널을 지정
		if (UWidget* Panel = GetActionPanel(ActionState))
		{
			WS_ActionPanels->SetActiveWidget(Panel);
		}
	}
}

void UNAActionPanelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 로비의 캐릭터 전환, 관전 전환 등 조종하는 Pawn이 바뀔 때마다 패널 갱신
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::HandlePossessedPawnChanged);
		HandlePossessedPawnChanged(nullptr, PlayerController->GetPawn());
	}
}

void UNAActionPanelWidget::NativeDestruct()
{
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::HandlePossessedPawnChanged);
	}

	UnbindPlayerForm();

	Super::NativeDestruct();
}

void UNAActionPanelWidget::HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	UnbindPlayerForm();

	// 관전 등으로 조종하는 Pawn이 없으면 행동 패널을 숨김
	SetActionPanelsVisible(NewPawn != nullptr);

	if (!NewPawn)
	{
		return;
	}

	if (NewPawn->IsA<AProfessorCharacter>())
	{
		SetActionState(EActionPanelState::Professor);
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
			SetActionState(EActionPanelState::Student);
		}
	}
	else if (NewPawn->IsA<ANAAnimalBase>())
	{
		SetActionState(EActionPanelState::Animal);
	}
}

void UNAActionPanelWidget::HandlePlayerFormChanged(EPlayerFormType Form)
{
	switch (Form)
	{
	case EPlayerFormType::Animal:
		SetActionState(EActionPanelState::Animal);
		break;
	case EPlayerFormType::Object:
		SetActionState(EActionPanelState::Object);
		break;
	case EPlayerFormType::Student:
		SetActionState(EActionPanelState::Student);
		break;
	default:
		break;
	}
}

void UNAActionPanelWidget::UnbindPlayerForm()
{
	if (UDisguiseComponent* Disguise = ObservedDisguiseComponent.Get())
	{
		Disguise->OnPlayerFormChanged.RemoveAll(this);
	}

	ObservedDisguiseComponent.Reset();
}

UWidget* UNAActionPanelWidget::GetActionPanel(EActionPanelState ActionState) const
{
	switch (ActionState)
	{
	case EActionPanelState::Student:
		return ActionPanel_Student;
	case EActionPanelState::Professor:
		return ActionPanel_Professor;
	case EActionPanelState::Animal:
		return ActionPanel_Animal;
	case EActionPanelState::Object:
		return ActionPanel_Object;
	default:
		return nullptr;
	}
}

void UNAActionPanelWidget::SetActionPanelsVisible(bool bVisible)
{
	if (WS_ActionPanels)
	{
		WS_ActionPanels->SetVisibility(bVisible
										   ? ESlateVisibility::Visible
										   : ESlateVisibility::Hidden);
	}
}
