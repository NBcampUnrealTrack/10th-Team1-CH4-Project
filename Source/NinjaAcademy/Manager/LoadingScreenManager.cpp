// Copyright OneBee Studios. All rights reserved.

#include "Manager/LoadingScreenManager.h"

#include "Blueprint/UserWidget.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Data/DataAsset/NAUIDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

void ULoadingScreenManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::HandlePreLoadMap);
	FWorldDelegates::OnSeamlessTravelStart.AddUObject(this, &ThisClass::HandleSeamlessTravelStart);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMap);
}

void ULoadingScreenManager::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FWorldDelegates::OnSeamlessTravelStart.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

	HideLoadingScreen();

	Super::Deinitialize();
}

void ULoadingScreenManager::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	if (WorldContext.OwningGameInstance != GetGameInstance())
	{
		return;
	}

	ShowLoadingScreen();
}

void ULoadingScreenManager::HandleSeamlessTravelStart(UWorld* CurrentWorld, const FString& MapName)
{
	if (!IsOwnWorld(CurrentWorld))
	{
		return;
	}

	ShowLoadingScreen();
}

void ULoadingScreenManager::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (!IsOwnWorld(LoadedWorld))
	{
		return;
	}

	HideLoadingScreen();
}

bool ULoadingScreenManager::IsOwnWorld(const UWorld* World) const
{
	return IsValid(World) && World->GetGameInstance() == GetGameInstance();
}

void ULoadingScreenManager::ShowLoadingScreen()
{
	if (IsShowingLoadingScreen())
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UGameViewportClient* ViewportClient = GameInstance->GetGameViewportClient();
	const UNAAdvancedFriendsGameInstance* NAGameInstance = Cast<UNAAdvancedFriendsGameInstance>(GameInstance);
	const UNAUIDataAsset* UIDataAsset = IsValid(NAGameInstance) ? NAGameInstance->GetUIDataAsset() : nullptr;
	if (!IsValid(ViewportClient) || !IsValid(UIDataAsset))
	{
		return;
	}

	UClass* WidgetClass = UIDataAsset->LoadingScreenClass.LoadSynchronous();
	if (WidgetClass == nullptr)
	{
		return;
	}

	// Owner를 GameInstance로 한다. 월드에 속한 위젯으로 만들면 이동 중 이전 월드와 함께 정리된다.
	LoadingWidget = CreateWidget<UUserWidget>(GameInstance, WidgetClass);
	if (!IsValid(LoadingWidget))
	{
		return;
	}

	LoadingSlateWidget = LoadingWidget->TakeWidget();
	ViewportClient->AddViewportWidgetContent(LoadingSlateWidget.ToSharedRef(), LoadingScreenZOrder);
}

void ULoadingScreenManager::HideLoadingScreen()
{
	if (!IsShowingLoadingScreen())
	{
		return;
	}

	// 게임을 종료할 때는 뷰포트가 먼저 사라질 수 있다.
	const UGameInstance* GameInstance = GetGameInstance();
	UGameViewportClient* ViewportClient = IsValid(GameInstance) ? GameInstance->GetGameViewportClient() : nullptr;
	if (IsValid(ViewportClient))
	{
		ViewportClient->RemoveViewportWidgetContent(LoadingSlateWidget.ToSharedRef());
	}

	LoadingSlateWidget.Reset();
	LoadingWidget = nullptr;
}
