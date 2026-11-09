// Copyright OneBee Studios. All rights reserved.

#include "Component/NAPlayerNameComponent.h"

#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Manager/GameEventManager.h"
#include "TimerManager.h"

UNAPlayerNameComponent::UNAPlayerNameComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetPivot(FVector2D(0.5, 1.0));
	SetDrawSize(FVector2D(240, 40));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
