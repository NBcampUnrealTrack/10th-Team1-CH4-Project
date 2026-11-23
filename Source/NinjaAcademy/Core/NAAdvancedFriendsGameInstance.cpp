// Copyright OneBee Studios. All rights reserved.

#include "NAAdvancedFriendsGameInstance.h"

#include "Core/NANicknameRule.h"
#include "Core/NAPlayerState.h"
#include "Core/NARoomCodeRule.h"
#include "Data/DataAsset/MapDataAsset.h"
#include "Data/DataAsset/NAUIDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/GameEventManager.h"
#include "Manager/SaveManager.h"
#include "Manager/SessionManager.h"
#include "Save/NASaveGame.h"
#include "UI/NAUIManagerSubsystem.h"

UNAAdvancedFriendsGameInstance::UNAAdvancedFriendsGameInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 초대 수락 시 부모 클래스의 자동 참가 및 자동 이동 방지
	bAutoJoinSessionOnAcceptedUserInviteReceived = false;
	bAutoTravelOnAcceptedUserInviteReceived = false;
}

void UNAAdvancedFriendsGameInstance::Init()
{
	Super::Init();

	// MapDataAsset 검증
	checkf(IsValid(MapDataAsset) == true, TEXT("[Map Data] MapDataAsset is invalid"));

	// UIDataAsset 검증
	checkf(IsValid(UIDataAsset) == true, TEXT("[UI Data] UIDataAsset is invalid"));

	SessionManager = GetSubsystem<USessionManager>();

	// SessionManager 이벤트 바인딩
	if (IsValid(SessionManager) == true)
	{
		// 세션 생성 완료 이벤트
		SessionManager->OnCreateSessionComplete.AddUObject(
			this,
			&UNAAdvancedFriendsGameInstance::HandleCreateSessionComplete);

		// 세션 검색 완료 이벤트
		SessionManager->OnFindSessionsComplete.AddUObject(
			this,
			&UNAAdvancedFriendsGameInstance::HandleFindSessionsComplete);

		// 세션 참가 완료 이벤트
		SessionManager->OnJoinSessionComplete.AddUObject(
			this,
			&UNAAdvancedFriendsGameInstance::HandleJoinSessionComplete);

		// 세션 제거 완료 이벤트
		SessionManager->OnDestroySessionComplete.AddUObject(
			this,
			&UNAAdvancedFriendsGameInstance::HandleDestroySessionComplete);

		// Steam 초대 수락 이벤트
		SessionManager->OnSessionInviteAccepted.AddUObject(
			this,
			&UNAAdvancedFriendsGameInstance::HandleSessionInviteAccepted);
	}

	// 네트워크 연결 실패 이벤트 바인딩
	GEngine->OnNetworkFailure().AddUObject(
		this,
		&UNAAdvancedFriendsGameInstance::HandleNetworkFailure);

	// GameEventManager 이벤트 바인딩
	UGameEventManager* GameEventManager = GetSubsystem<UGameEventManager>();

	if (IsValid(GameEventManager) == true)
	{
		GameEventManager->OnJoinInProgressAllowedChanged.AddUObject(this, &ThisClass::HandleJoinInProgressAllowedChanged);
	}
}

void UNAAdvancedFriendsGameInstance::Shutdown()
{
	// SessionManager 이벤트 바인딩 해제
	if (IsValid(SessionManager) == true)
	{
		SessionManager->OnCreateSessionComplete.RemoveAll(this);
		SessionManager->OnFindSessionsComplete.RemoveAll(this);
		SessionManager->OnJoinSessionComplete.RemoveAll(this);
		SessionManager->OnDestroySessionComplete.RemoveAll(this);
		SessionManager->OnSessionInviteAccepted.RemoveAll(this);
	}

	// GEngine 이벤트 바인딩 해제
	GEngine->OnNetworkFailure().RemoveAll(this);

	// GameEventManager 이벤트 바인딩 해제
	UGameEventManager* GameEventManager = GetSubsystem<UGameEventManager>();

	if (IsValid(GameEventManager) == true)
	{
		GameEventManager->OnJoinInProgressAllowedChanged.RemoveAll(this);
	}

	ClearPendingInvite();

	SessionManager = nullptr;

	Super::Shutdown();
}

void UNAAdvancedFriendsGameInstance::CreateGameSession(
	int32 MaxPlayers,
	bool bIsPrivate)
{
	if (IsValid(SessionManager) == false)
	{
		return;
	}

	// 기존 세션이 남아 있는지 확인
	if (SessionManager->HasNamedSession() == true)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] Existing session detected."));

		return;
	}

	// 방 목록에 표시할 방장 닉네임. 닉네임 변경 시 함께 갱신되는 저장 데이터에서 가져옴
	FString HostNickname;

	if (const USaveManager* SaveManager = GetSubsystem<USaveManager>())
	{
		if (const UNASaveGame* SaveGame = SaveManager->GetSaveGame())
		{
			HostNickname = SaveGame->PlayerData.Nickname;
		}
	}

	// 저장 데이터가 없거나 규칙에 맞지 않으면 기본 닉네임으로 대체
	HostNickname = NANicknameRule::SanitizeOrDefault(this, HostNickname);

	if (SessionManager->CreateSession(MaxPlayers, bIsPrivate, HostNickname) == false)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] CreateSession request failed."));
	}
}

void UNAAdvancedFriendsGameInstance::FindGameSessions()
{
	if (IsValid(SessionManager) == false)
	{
		return;
	}

	if (SessionManager->FindSessions() == false)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] FindSessions request failed."));

		// 방 목록 검색이 실패하면 이전 목록을 비우고 실패를 알림
		RoomList.Reset();
		OnRoomListUpdated.Broadcast(false);
	}
}

void UNAAdvancedFriendsGameInstance::JoinGameSession(
	const FOnlineSessionSearchResult& SearchResult,
	int32 ControllerId)
{
	if (IsValid(SessionManager) == false)
	{
		return;
	}

	if (SessionManager->JoinSession(SearchResult, ControllerId) == false)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] JoinSession request failed."));
	}
}

void UNAAdvancedFriendsGameInstance::JoinGameSessionByRoomCode(const FString& RoomCode)
{
	if (IsValid(SessionManager) == false)
	{
		return;
	}

	// 앞뒤 공백과 대소문자 전환 후, 방 코드 규칙이 맞는지 검사
	const FString NormalizedRoomCode = NARoomCodeRule::Normalize(RoomCode);

	if (NARoomCodeRule::IsValidCode(NormalizedRoomCode) == false)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			FString::Printf(
				TEXT("[Session] Invalid room code: %s"),
				*RoomCode));

		return;
	}

	// 검색 완료 이벤트에서 방 코드 검색인지 구분하기 위해 요청 전에 기록
	bPendingRoomCodeJoin = true;
	PendingRoomCode = NormalizedRoomCode;

	if (SessionManager->FindSessionsByRoomCode(NormalizedRoomCode) == false)
	{
		bPendingRoomCodeJoin = false;
		PendingRoomCode.Reset();

		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] FindSessionsByRoomCode request failed."));
	}
}

void UNAAdvancedFriendsGameInstance::LeaveGameSession()
{
	if (IsValid(SessionManager) == false)
	{
		return;
	}

	// 기존 세션이 없다면 바로 메인 메뉴로 이동
	if (SessionManager->HasNamedSession() == false)
	{
		ReturnToMainMenu();
		return;
	}

	bIsLeavingSession = true;
	bShouldTravelToMainMenu = true;

	if (SessionManager->DestroySession() == false)
	{
		bIsLeavingSession = false;
		bShouldTravelToMainMenu = false;

		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] Leave session request failed."));
	}
}

const TArray<FRoomInfo>& UNAAdvancedFriendsGameInstance::GetRoomList() const
{
	return RoomList;
}

void UNAAdvancedFriendsGameInstance::HandleCreateSessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		bWasSuccessful ? FColor::Green : FColor::Red,
		bWasSuccessful
			? TEXT("[Session] CreateSession succeeded.")
			: TEXT("[Session] CreateSession failed."));

	if (bWasSuccessful == false)
	{
		return;
	}

	HostLobby();
}

void UNAAdvancedFriendsGameInstance::HandleFindSessionsComplete(
	bool bWasSuccessful)
{
	// 방 코드 검색 여부를 꺼내고 대기 상태 초기화
	const bool bIsRoomCodeSearch = bPendingRoomCodeJoin;
	const FString RoomCode = PendingRoomCode;

	bPendingRoomCodeJoin = false;
	PendingRoomCode.Reset();

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		bWasSuccessful ? FColor::Green : FColor::Red,
		bWasSuccessful
			? TEXT("[Session] FindSessions completed.")
			: TEXT("[Session] FindSessions failed."));

	if (bWasSuccessful == false)
	{
		// 방 목록 검색이 실패하면 이전 목록을 비우고 실패를 알림
		if (bIsRoomCodeSearch == false)
		{
			RoomList.Reset();
			OnRoomListUpdated.Broadcast(false);
		}

		return;
	}

	if (IsValid(SessionManager) == false)
	{
		return;
	}

	const TArray<FOnlineSessionSearchResult>& SearchResults =
		SessionManager->GetSearchResults();

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		FColor::Cyan,
		FString::Printf(
			TEXT("[Session] Search Results: %d"),
			SearchResults.Num()));

	// 방 코드 검색이면 결과 목록 표시 없이 바로 참가
	if (bIsRoomCodeSearch == true)
	{
		JoinRoomCodeSearchResult(RoomCode, SearchResults);
		return;
	}

	// 방 목록 검색이면 참가 가능한 방만 골라 목록을 갱신하고 알림
	UpdateRoomList(SearchResults);

	OnRoomListUpdated.Broadcast(true);
}

void UNAAdvancedFriendsGameInstance::HandleJoinSessionComplete(
	FName SessionName,
	EOnJoinSessionCompleteResult::Type Result)
{
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] JoinSession failed."));

		if (bPendingInviteJoin == true)
		{
			ClearPendingInvite();
		}

		return;
	}

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		FColor::Green,
		TEXT("[Session] JoinSession succeeded."));

	TravelToSession(SessionName);

	if (bPendingInviteJoin == true)
	{
		ClearPendingInvite();
	}
}

void UNAAdvancedFriendsGameInstance::HandleDestroySessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[Session] DestroySession Completed: %s"),
		bWasSuccessful ? TEXT("Success") : TEXT("Failed"));

	// 초대받은 세션 참가 처리
	if (bPendingInviteJoin == true)
	{
		if (bWasSuccessful == true)
		{
			JoinPendingInviteSession();
		}
		else
		{
			ClearPendingInvite();
		}

		return;
	}

	// 일반적인 세션 나가기 처리
	if (bShouldTravelToMainMenu == true)
	{
		bShouldTravelToMainMenu = false;
		bIsLeavingSession = false;

		if (bWasSuccessful == true)
		{
			ReturnToMainMenu();
		}
		else
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[Session] Failed to destroy session."));
		}
	}
}

void UNAAdvancedFriendsGameInstance::HandleSessionInviteAccepted(
	const bool bWasSuccessful,
	const int32 ControllerId,
	FUniqueNetIdPtr UserId,
	const FOnlineSessionSearchResult& InviteResult)
{
	if (bWasSuccessful == false || InviteResult.IsValid() == false)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Red,
			TEXT("[Session] Invite acceptance failed."));

		return;
	}

	if (IsValid(SessionManager) == false)
	{
		return;
	}

	// 이전에 대기 중인 초대 정보 초기화
	ClearPendingInvite();

	PendingInviteResult = InviteResult;
	PendingInviteControllerId = ControllerId;
	bPendingInviteJoin = true;

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		FColor::Green,
		TEXT("[Session] Invite accepted."));

	// 기존 세션이 있다면 제거한 후 초대받은 세션 참가
	if (SessionManager->HasNamedSession() == true)
	{
		if (SessionManager->DestroySession() == false)
		{
			ClearPendingInvite();

			UE_LOG(LogTemp, Error,
				   TEXT("[Session] Failed to destroy existing session."));
		}

		return;
	}

	JoinPendingInviteSession();
}

void UNAAdvancedFriendsGameInstance::HandleNetworkFailure(
	UWorld* World,
	UNetDriver* NetDriver,
	ENetworkFailure::Type FailureType,
	const FString& ErrorString)
{
	UE_LOG(
		LogTemp,
		Error,
		TEXT("[Network] Failure Type: %d, Error: %s"),
		static_cast<int32>(FailureType),
		*ErrorString);

	if (IsValid(SessionManager) == false)
	{
		return;
	}

	// 이미 세션 종료 처리가 진행 중이면 중복 요청하지 않음
	if (bIsLeavingSession == true)
	{
		return;
	}

	bIsLeavingSession = true;
	bShouldTravelToMainMenu = true;

	// 로컬 세션이 없다면 바로 메인 메뉴로 이동
	if (SessionManager->HasNamedSession() == false)
	{
		bIsLeavingSession = false;
		bShouldTravelToMainMenu = false;

		ReturnToMainMenu();
		return;
	}

	// 로컬 세션 정리
	if (SessionManager->DestroySession() == false)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[Network] Failed to start DestroySession."));

		bIsLeavingSession = false;
		bShouldTravelToMainMenu = false;

		// 세션 제거 요청 자체가 시작되지 못했으므로
		// 우선 메인 메뉴로 이동하되, 로컬 세션이 남을 수 있음
		ReturnToMainMenu();
	}
}

void UNAAdvancedFriendsGameInstance::HandleJoinInProgressAllowedChanged(bool bIsAllowed)
{
	// 기존 세션 설정
	FOnlineSessionSettings* CurrentSettings = SessionManager->GetSessionSettings();

	if (CurrentSettings == nullptr)
	{
		return;
	}

	// 변경할 세션 설정
	FOnlineSessionSettings NewSettings = *CurrentSettings;

	NewSettings.bAllowInvites = bIsAllowed;
	NewSettings.bAllowJoinInProgress = bIsAllowed;
	NewSettings.bAllowJoinViaPresence = bIsAllowed;
	// FriendsOnly가 켜지면 Steam 로비가 친구 전용으로 바뀌어 방 코드 검색에 걸리지 않으므로 항상 끔
	NewSettings.bAllowJoinViaPresenceFriendsOnly = false;

	// 세션 설정 업데이트
	SessionManager->UpdateSessionSettings(NewSettings);
}

void UNAAdvancedFriendsGameInstance::JoinPendingInviteSession()
{
	if (bPendingInviteJoin == false)
	{
		return;
	}

	JoinGameSession(
		PendingInviteResult,
		PendingInviteControllerId);
}

void UNAAdvancedFriendsGameInstance::ClearPendingInvite()
{
	PendingInviteResult = FOnlineSessionSearchResult();
	PendingInviteControllerId = 0;
	bPendingInviteJoin = false;
}

void UNAAdvancedFriendsGameInstance::JoinRoomCodeSearchResult(
	const FString& RoomCode,
	const TArray<FOnlineSessionSearchResult>& SearchResults)
{
	for (const FOnlineSessionSearchResult& SearchResult : SearchResults)
	{
		// Steam 검색 필터를 통과한 결과지만, 방 코드가 정확히 같은지 한 번 더 확인
		FString ResultRoomCode;

		if (SearchResult.Session.SessionSettings.Get(SETTING_ROOMCODE, ResultRoomCode) == false)
		{
			continue;
		}

		if (ResultRoomCode.Equals(RoomCode, ESearchCase::CaseSensitive) == false)
		{
			continue;
		}

		JoinGameSession(SearchResult);
		return;
	}

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		FColor::Red,
		FString::Printf(
			TEXT("[Session] No session found for room code: %s"),
			*RoomCode));
}

void UNAAdvancedFriendsGameInstance::UpdateRoomList(
	const TArray<FOnlineSessionSearchResult>& SearchResults)
{
	RoomList.Reset();

	for (const FOnlineSessionSearchResult& SearchResult : SearchResults)
	{
		if (SearchResult.IsValid() == false)
		{
			continue;
		}

		const FOnlineSession& Session = SearchResult.Session;
		const FOnlineSessionSettings& Settings = Session.SessionSettings;

		// 비밀방 제외 (공개 슬롯 없음)
		if (Settings.NumPublicConnections <= 0)
		{
			continue;
		}

		// 꽉 찬 방 제외 (남은 자리 없음)
		if (Session.NumOpenPublicConnections <= 0)
		{
			continue;
		}

		// 입장 불가능한 경우 제외 (카운트다운 or 게임 중 제외)
		if (Settings.bAllowJoinInProgress == false)
		{
			continue;
		}

		// 방장 닉네임 (Base64를 풀어 복원, 없거나 형식이 맞지 않으면 Steam 프로필 이름으로 대체)
		FString HostNickname;

		if (USessionManager::GetHostNickname(Settings, HostNickname) == false)
		{
			HostNickname = Session.OwningUserName;
		}

		// 방 정보
		FRoomInfo& RoomInfo = RoomList.AddDefaulted_GetRef();

		RoomInfo.HostNickname = NANicknameRule::SanitizeOrDefault(this, HostNickname);
		RoomInfo.MaxPlayers = Settings.NumPublicConnections;
		RoomInfo.CurrentPlayers = Settings.NumPublicConnections - Session.NumOpenPublicConnections;
		RoomInfo.SearchResult = SearchResult;
	}

	// 인원이 많은 방부터 표시 (현재 인원 비율 내림차순)
	RoomList.StableSort(
		[](const FRoomInfo& A, const FRoomInfo& B)
		{
			const float RatioA = A.MaxPlayers > 0
									 ? static_cast<float>(A.CurrentPlayers) / A.MaxPlayers
									 : 0.f;

			const float RatioB = B.MaxPlayers > 0
									 ? static_cast<float>(B.CurrentPlayers) / B.MaxPlayers
									 : 0.f;

			return RatioA > RatioB;
		});
}

void UNAAdvancedFriendsGameInstance::ReturnToMainMenu()
{
	checkf(MapDataAsset->MainMenuMap.IsNull() == false, TEXT("[Map Data] MapDataAsset's MainMenuMap is null"));

	const FString MapPath = MapDataAsset->MainMenuMap.ToSoftObjectPath().GetLongPackageName();

	if (MapPath.IsEmpty() == true)
	{
		return;
	}

	if (ULocalPlayer* LocalPlayer = GetFirstGamePlayer())
	{
		if (UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>())
		{
			UIManager->ClosePopup();
			UIManager->CloseCurrentScreen();
		}
	}

	UGameplayStatics::OpenLevel(
		this,
		FName(*MapPath));
}

void UNAAdvancedFriendsGameInstance::HostLobby()
{
	checkf(MapDataAsset->LobbyMap.IsNull() == false, TEXT("[Map Data] MapDataAsset's LobbyMap is null"));

	const FString& MapPath = MapDataAsset->LobbyMap.ToSoftObjectPath().GetLongPackageName();

	UGameplayStatics::OpenLevel(
		this,
		FName(*MapPath),
		true,
		TEXT("listen"));
}

void UNAAdvancedFriendsGameInstance::TravelToLobby()
{
	// 서버 맵 전환 - 로비
	ServerTravelToMap(MapDataAsset->LobbyMap);
}

void UNAAdvancedFriendsGameInstance::TravelToGame(EGameMapType GameMapType)
{
	// 게임 맵
	TSoftObjectPtr<UWorld> GameMap = MapDataAsset->GameMaps[GameMapType].Map;

	// 서버 맵 전환 - 게임
	ServerTravelToMap(GameMap);
}

void UNAAdvancedFriendsGameInstance::ServerTravelToMap(const TSoftObjectPtr<UWorld>& Map)
{
	// 맵 에셋 경로
	const FSoftObjectPath MapPath = Map.ToSoftObjectPath().GetLongPackageName();

	// 맵 이동
	GetWorld()->ServerTravel(MapPath.ToString());
}

void UNAAdvancedFriendsGameInstance::TravelToSession(const FName& SessionName)
{
	if (IsValid(SessionManager) == false)
	{
		return;
	}

	FString ConnectString;

	const bool bResolved =
		SessionManager->GetResolvedConnectString(
			SessionName,
			ConnectString);

	UE_LOG(LogTemp, Warning,
		   TEXT("[Session] Resolve Connect String: %s"),
		   bResolved ? TEXT("Success") : TEXT("Failed"));

	if (bResolved == false)
	{
		return;
	}

	UE_LOG(LogTemp, Warning,
		   TEXT("[Session] Connect String: %s"),
		   *ConnectString);

	APlayerController* PlayerController =
		GetFirstLocalPlayerController();

	if (IsValid(PlayerController) == false)
	{
		UE_LOG(LogTemp, Error,
			   TEXT("[Session] PlayerController is invalid."));

		return;
	}

	// 내 닉네임을 접속 URL 옵션으로 함께 전달
	// 서버가 Login 단계(ANALobbyGameMode::InitNewPlayer)에서 바로 읽어 PlayerState에 적용하므로,
	// 입장 후 ClientInitialize의 Server RPC 왕복을 기다리지 않고 첫 복제부터 실제 닉네임이 전달됨
	ANAPlayerState* LocalPlayerState = PlayerController->GetPlayerState<ANAPlayerState>();
	if (IsValid(LocalPlayerState))
	{
		FString Nickname = LocalPlayerState->GetNickname();
		if (Nickname.IsEmpty() == false)
		{
			// 한글/공백/'?'/'=' 등이 URL 옵션 파싱을 깨지 않도록 인코딩
			ConnectString += FString::Printf(
				TEXT("?%s=%s"),
				NANicknameRule::ConnectOptionKey,
				*FGenericPlatformHttp::UrlEncode(Nickname));
		}
	}

	UE_LOG(LogTemp, Warning,
		   TEXT("[Session] ClientTravel Called"));

	PlayerController->ClientTravel(
		ConnectString,
		TRAVEL_Absolute);
}
