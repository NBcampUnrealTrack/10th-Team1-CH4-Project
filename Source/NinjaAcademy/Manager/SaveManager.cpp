// Copyright OneBee Studios. All rights reserved.

#include "Manager/SaveManager.h"

#include "Core/NANicknameRule.h"
#include "Core/NAPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "Save/NASaveGame.h"

void USaveManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// UGameEventManager 우선 초기화 보장
	Collection.InitializeDependency<UGameEventManager>();
	// 닉네임 최대 길이를 읽기 위해 먼저 초기화
	Collection.InitializeDependency<UGameSettingManager>();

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

	// 저장된 닉네임이 현재 규칙에 맞지 않으면(예전 데이터, 신규 유저의 빈 값 등) 수정
	FString& SavedNickname = LoadedSaveGame->PlayerData.Nickname;
	const FString CleanNickname = NANicknameRule::SanitizeOrDefault(GetGameInstance(), SavedNickname);

	// FString의 ==, != 는 대소문자를 구분하지 않으므로 Equals로 비교
	if (!SavedNickname.Equals(CleanNickname, ESearchCase::CaseSensitive))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Save Manager] Saved nickname violated the rule, corrected: '%s' -> '%s'"),
			   *SavedNickname, *CleanNickname);

		SavedNickname = CleanNickname;
		SaveGame(); // 종료 때만 저장되므로, 수정한 값을 바로 디스크에 반영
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

bool USaveManager::SaveSettingsData(const FSettingsData& NewSettingsData)
{
	if (IsValid(LoadedSaveGame) == false)
	{
		return false;
	}

	LoadedSaveGame->SettingsData = NewSettingsData;
	return SaveGame();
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
