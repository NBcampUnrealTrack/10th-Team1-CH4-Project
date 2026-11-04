// Copyright OneBee Studios. All rights reserved.


#include "UI/NAGameHUDWidget.h"

#include "AI/NAAnimalBase.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Components/WidgetSwitcher.h"
#include "GameFramework/PlayerController.h"

void UNAGameHUDWidget::SetActionState(EGameHUDActionState ActionState)
{
	if (WS_ActionPanels)
	{
		// Designer의 학생, 교수, 동물, 사물 패널 순서에 대응한다.
		WS_ActionPanels->SetActiveWidgetIndex(static_cast<int32>(ActionState));
	}
}

void UNAGameHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::HandlePossessedPawnChanged);
		HandlePossessedPawnChanged(nullptr, PlayerController->GetPawn());
	}
}

void UNAGameHUDWidget::NativeDestruct()
{
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::HandlePossessedPawnChanged);
	}

	Super::NativeDestruct();
}

void UNAGameHUDWidget::HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	if (!NewPawn)
	{
		return;
	}

	if (NewPawn->IsA<AProfessorCharacter>())
	{
		SetActionState(EGameHUDActionState::Professor);
	}
	else if (NewPawn->IsA<AStudentCharacter>())
	{
		SetActionState(EGameHUDActionState::Student);
	}
	else if (NewPawn->IsA<ANAAnimalBase>())
	{
		SetActionState(EGameHUDActionState::Animal);
	}
}

