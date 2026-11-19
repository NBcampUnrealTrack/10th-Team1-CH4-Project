// Copyright OneBee Studios. All rights reserved.

#include "Manager/LoadingScreenManager.h"

#include "Blueprint/UserWidget.h"
#include "ContentStreaming.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Data/DataAsset/NAUIDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Manager/GameSettingManager.h"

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

	// 이전 이동의 준비 조건을 기다리는 중에 다시 이동하면, 새 이동의 로드가 끝난 뒤 다시 기다린다.
	StopReadyCheck();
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

	StopReadyCheck();
	ShowLoadingScreen();
}

void ULoadingScreenManager::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (!IsOwnWorld(LoadedWorld) || !IsShowingLoadingScreen())
	{
		return;
	}

	// 맵 로드가 끝나도 액터 복제, 텍스처 스트리밍이 끝나기 전에는 화면이 하나씩 채워지는 게 보이므로 바로 끄지 않는다.
	StartReadyCheck(LoadedWorld);
}

void ULoadingScreenManager::StartReadyCheck(UWorld* LoadedWorld)
{
	StopReadyCheck();

	const UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	if (!IsValid(GameSettingManager))
	{
		HideLoadingScreen();
		return;
	}

	ReadyCheckWorld = LoadedWorld;
	MapLoadedTime = FPlatformTime::Seconds();
	MinHoldTime = GameSettingManager->GetLoadingScreenMinHoldTime();
	MaxHoldTime = GameSettingManager->GetLoadingScreenMaxHoldTime();

	ReadyCheckTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &ThisClass::TickReadyCheck), ReadyCheckInterval);
}

void ULoadingScreenManager::StopReadyCheck()
{
	if (ReadyCheckTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(ReadyCheckTickerHandle);
		ReadyCheckTickerHandle.Reset();
	}

	ReadyCheckWorld.Reset();
}

bool ULoadingScreenManager::TickReadyCheck(float DeltaTime)
{
	const double HeldTime = FPlatformTime::Seconds() - MapLoadedTime;

	// 최대 유지 시간이 지나면 조건과 관계없이 끈다. (스트리밍이 계속 남아 있는 등 조건이 채워지지 않아도 화면이 계속 막히지 않게)
	const bool bTimedOut = HeldTime >= MaxHoldTime;
	if (bTimedOut == false && (HeldTime < MinHoldTime || IsWorldReady() == false))
	{
		// 계속 확인한다.
		return true;
	}

	// false를 반환하면 Ticker에서 알아서 제거되므로 핸들만 비운다.
	ReadyCheckTickerHandle.Reset();
	HideLoadingScreen();
	return false;
}

bool ULoadingScreenManager::IsWorldReady() const
{
	const UWorld* World = ReadyCheckWorld.Get();
	if (!IsValid(World))
	{
		// 월드가 이미 사라졌으면 기다릴 대상이 없다. (다음 이동이 로딩 화면을 다시 띄운다)
		return true;
	}

	// GameState: 클라이언트는 서버에서 복제되어 도착해야 생긴다.
	if (World->GetGameState() == nullptr)
	{
		return false;
	}

	// 로컬 PlayerController: 하드 이동한 클라이언트는 서버 접속이 끝나야 생긴다.
	if (GetGameInstance()->GetFirstLocalPlayerController(World) == nullptr)
	{
		return false;
	}

	// 텍스처, 메시 스트리밍: 불러올 리소스가 남아 있으면 흐릿한 텍스처나 낮은 LOD가 보인다.
	if (IStreamingManager::Get().GetNumWantingResources() > 0)
	{
		return false;
	}

	return true;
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
	StopReadyCheck();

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
