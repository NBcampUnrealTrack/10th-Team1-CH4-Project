// Copyright OneBee Studios. All rights reserved.

#include "Component/NAPlayerNameComponent.h"

#include "TimerManager.h"

#include "Blueprint/UserWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Manager/GameEventManager.h"

UNAPlayerNameComponent::UNAPlayerNameComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetPivot(FVector2D(0.5, 1.0));
	SetDrawSize(FVector2D(240, 40));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UNAPlayerNameComponent::SetProfessorNickname()
{
	UUserWidget* NameWidget = GetUserWidgetObject();
	if (!IsValid(NameWidget))
	{
		return;
	}

	UTextBlock* NameText = Cast<UTextBlock>(NameWidget->GetWidgetFromName(TEXT("TXT_Nickname")));
	if (!IsValid(NameText))
	{
		return;
	}

	NameText->SetColorAndOpacity(FColor::Red);
}

void UNAPlayerNameComponent::SetNicknameReady(bool bIsReady)
{
	UUserWidget* NameWidget = GetUserWidgetObject();
	if (!IsValid(NameWidget))
	{
		return;
	}

	UImage* NameReadyIcon = Cast<UImage>(NameWidget->GetWidgetFromName(TEXT("IMG_Ready")));
	if (!IsValid(NameReadyIcon))
	{
		return;
	}

	ESlateVisibility Visibility = bIsReady ? ESlateVisibility::Visible : ESlateVisibility::Hidden;
	NameReadyIcon->SetVisibility(Visibility);
}

void UNAPlayerNameComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnPlayerNicknameUpdated.AddWeakLambda(this,
														  [this](const ANAPlayerState* UpdatedState, const FString&)
														  {
															  const APawn* Pawn = Cast<APawn>(GetOwner());
															  if (Pawn && Pawn->GetPlayerState() == UpdatedState)
															  {
																  RefreshPlayerName();
															  }
														  });
			Events->OnPlayerReadyStateUpdated.AddWeakLambda(this,
															[this](const ANAPlayerState* UpdatedState, bool bIsReady)
															{
																if (IsValid(GetOwner()))
																{
																	const APawn* Pawn = Cast<APawn>(GetOwner());
																	if (IsValid(Pawn) && Pawn->GetPlayerState() == UpdatedState)
																	{
																		SetNicknameReady(bIsReady);
																	}
																}
															});
		}
	}

	// PlayerState and the widget can become available after BeginPlay on clients.
	GetWorld()->GetTimerManager().SetTimer(
		RefreshTimer, this, &ThisClass::RefreshPlayerName, 0.2f, true);
	RefreshPlayerName();
}

void UNAPlayerNameComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnPlayerNicknameUpdated.RemoveAll(this);
			Events->OnPlayerReadyStateUpdated.RemoveAll(this);
		}
	}
	GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
	Super::EndPlay(EndPlayReason);
}

void UNAPlayerNameComponent::RefreshPlayerName()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const ANAPlayerState* NameState = Pawn ? Pawn->GetPlayerState<ANAPlayerState>() : nullptr;
	if (!NameState)
	{
		SetVisibility(false);
		return;
	}

	UUserWidget* NameWidget = GetUserWidgetObject();
	UTextBlock* NameText = NameWidget ? Cast<UTextBlock>(NameWidget->GetWidgetFromName(TEXT("TXT_Nickname"))) : nullptr;
	const FString Nickname = NameState->GetNickname();
	if (!NameText || Nickname.IsEmpty())
	{
		SetVisibility(false);
		return;
	}

	NameText->SetText(FText::FromString(Nickname));
	SetVisibility(true);
	GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
}
