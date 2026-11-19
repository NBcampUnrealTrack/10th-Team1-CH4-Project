// Copyright OneBee Studios. All rights reserved.

#include "Manager/LoadingScreenManager.h"

#include "Blueprint/UserWidget.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Data/DataAsset/NAUIDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"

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

	// 하드 이동은 이 함수가 끝나면 로드가 끝날 때까지 게임 스레드가 멈춰서 화면이 갱신되지 않는다.
	// 로딩 화면을 지금 한 번 그려 두어야 로드하는 동안 화면에 남는다. (Seamless 이동은 로드 중에도 게임 스레드가 돌아서 필요 없다)
	ForceDrawLoadingScreen();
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

void ULoadingScreenManager::ForceDrawLoadingScreen()
{
	if (!IsShowingLoadingScreen() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	// 엔진도 창을 바로 다시 그려야 할 때 같은 방법을 쓴다. (UGameEngine::CreateGameWindow)
	FSlateApplication::Get().Tick();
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
