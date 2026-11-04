// Copyright OneBee Studios. All rights reserved.


#include "UI/NALobbyHUDWidget.h"

#include "Components/TextBlock.h"
#include "Core/NAGameState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Manager/GameEventManager.h"

void UNALobbyHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnReadyPlayerCountUpdated.AddUObject(this, &ThisClass::HandlePlayerCountUpdated);
			Events->OnCurrentPlayerCountUpdated.AddUObject(this, &ThisClass::HandlePlayerCountUpdated);
		}
	}

	// HUD가 먼저 생성된 경우 GameState 설정 시 초기 표시
	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.AddUObject(this, &ThisClass::HandleGameStateSet);
	}

	RefreshReadyCount();
}

void UNALobbyHUDWidget::NativeDestruct()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnReadyPlayerCountUpdated.RemoveAll(this);
			Events->OnCurrentPlayerCountUpdated.RemoveAll(this);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UNALobbyHUDWidget::HandleGameStateSet(AGameStateBase*)
{
	RefreshReadyCount();
}

void UNALobbyHUDWidget::HandlePlayerCountUpdated(int32)
{
	RefreshReadyCount();
}

void UNALobbyHUDWidget::RefreshReadyCount()
{
	const UWorld* World = GetWorld();
	const ANAGameState* GameState = World ? World->GetGameState<ANAGameState>() : nullptr;
	if (!GameState || !TXT_ReadyCount)
	{
		return;
	}

	TXT_ReadyCount->SetText(FText::Format(
		NSLOCTEXT("LobbyHUD", "ReadyCount", "준비 {0}/{1}"),
		FText::AsNumber(GameState->GetReadyPlayerCount()),
		FText::AsNumber(GameState->GetCurrentPlayerCount())));
}

