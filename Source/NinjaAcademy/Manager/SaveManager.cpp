// Copyright OneBee Studios. All rights reserved.

#include "Manager/SaveManager.h"

#include "Core/NAPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/GameEventManager.h"
#include "Save/NASaveGame.h"

void USaveManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// UGameEventManager 우선 초기화 보장
	Collection.InitializeDependency<UGameEventManager>();

	UGameInstance* GameInstance = GetGameInstance();
	if (IsValid(GameInstance) == true)
	{
		UGameEventManager* GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();
		if (IsValid(GameEventManager) == true)
		{
			// GameEventManager 이벤트 바인딩
			GameEventManager->OnPlayerNicknameUpdated.AddUObject(this, &ThisClass::HandlePlayerNicknameUpdated);
		}
	}

	// 로드
	LoadGame();
}

void USaveManager::Deinitialize()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (IsValid(GameInstance) == true)
	{
		UGameEventManager* GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();
		if (IsValid(GameEventManager) == true)
		{
			// GameEventManager 이벤트 바인딩 해제
			GameEventManager->OnPlayerNicknameUpdated.RemoveAll(this);
		}
	}

	// 저장
	SaveGame();

	Super::Deinitialize();
}

void USaveManager::LoadGame()
{
	// 로드
	LoadedSaveGame = Cast<UNASaveGame>(UGameplayStatics::LoadGameFromSlot(
		SaveSlotName,
		UserIndex));

	// 로드 실패 시 새로 생성
	if (IsValid(LoadedSaveGame) == false)
	{
		LoadedSaveGame = Cast<UNASaveGame>(UGameplayStatics::CreateSaveGameObject(UNASaveGame::StaticClass()));
	}

	// LoadedSaveGame 유효성 검증
	if (IsValid(LoadedSaveGame) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("[Save Manager] LoadedSaveGame is invalid"));
		return;
	}

	// 로드 완료 이벤트
	UGameInstance* GameInstance = GetGameInstance();
	if (IsValid(GameInstance) == true)
	{
		UGameEventManager* GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();
		if (IsValid(GameEventManager) == true)
		{
			GameEventManager->OnSaveGameLoaded.Broadcast(LoadedSaveGame);
		}
	}
}

bool USaveManager::SaveGame()
{
	// LoadedSaveGame 유효성 검증
	if (IsValid(LoadedSaveGame) == false)
	{
		return false;
	}

	// 저장
	const bool bSaveSucceeded = UGameplayStatics::SaveGameToSlot(
		LoadedSaveGame,
		SaveSlotName,
		UserIndex);

	if (bSaveSucceeded == false)
	{
		UE_LOG(LogTemp, Error, TEXT("[Save Manager] Failed to save game"));
	}

	return bSaveSucceeded;
}

bool USaveManager::SaveNickname(const FString& Nickname)
{
	if (!IsValid(LoadedSaveGame) || Nickname.IsEmpty())
	{
		return false;
	}

	FString PreviousNickname = LoadedSaveGame->PlayerData.Nickname;
	LoadedSaveGame->PlayerData.Nickname = Nickname;
	if (SaveGame())
	{
		return true;
	}

	LoadedSaveGame->PlayerData.Nickname = MoveTemp(PreviousNickname);
	return false;
}

const UNASaveGame* USaveManager::GetSaveGame() const
{
	return LoadedSaveGame;
}

void USaveManager::HandlePlayerNicknameUpdated(const ANAPlayerState* NAPlayerState, const FString& NewNickname)
{
	if (IsValid(LoadedSaveGame) == false ||
		IsValid(NAPlayerState) == false)
	{
		return;
	}

	// 로컬 플레이어 검증
	const APlayerController* LocalController = GetGameInstance()->GetFirstLocalPlayerController();
	const ANAPlayerState* LocalPlayerState = LocalController
												 ? LocalController->GetPlayerState<ANAPlayerState>()
												 : nullptr;

	if (NAPlayerState != LocalPlayerState)
	{
		return;
	}

	LoadedSaveGame->PlayerData.Nickname = NewNickname;
}

const FString USaveManager::SaveSlotName = TEXT("Save");
