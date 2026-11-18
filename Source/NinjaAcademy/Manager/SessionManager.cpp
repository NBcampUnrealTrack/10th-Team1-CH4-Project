// Copyright OneBee Studios. All rights reserved.

#include "Manager/SessionManager.h"

#include "OnlineSubsystem.h"

#include "Core/NALobbyStringCodec.h"
#include "Core/NARoomCodeRule.h"
#include "Engine/Engine.h"
#include "Misc/App.h"
#include "Online/OnlineSessionNames.h"

void USessionManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	InitializeSessionInterface();
}

void USessionManager::Deinitialize()
{
	FinishSessionOperation();

	if (SessionInterface.IsValid() == true)
	{
		if (InviteAcceptedDelegateHandle.IsValid() == true)
		{
			SessionInterface->ClearOnSessionUserInviteAcceptedDelegate_Handle(
				InviteAcceptedDelegateHandle);

			InviteAcceptedDelegateHandle.Reset();
		}
	}

	SessionSearch.Reset();
	SessionInterface.Reset();

	Super::Deinitialize();
}

bool USessionManager::InitializeSessionInterface()
{
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (OnlineSubsystem == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("OnlineSubsystem is nullptr."));
		return false;
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("OnlineSubsystem Name: %s"),
		*OnlineSubsystem->GetSubsystemName().ToString());

	SessionInterface = OnlineSubsystem->GetSessionInterface();

	if (SessionInterface.IsValid() == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionInterface is invalid."));
		return false;
	}

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		FColor::Cyan,
		FString::Printf(
			TEXT("[Session] OnlineSubsystem: %s"),
			*OnlineSubsystem->GetSubsystemName().ToString()));

	// Steam 초대 수락 이벤트 등록
	InviteAcceptedDelegateHandle =
		SessionInterface->AddOnSessionUserInviteAcceptedDelegate_Handle(
			FOnSessionUserInviteAcceptedDelegate::CreateUObject(
				this,
				&USessionManager::HandleSessionUserInviteAccepted));

	return true;
}

bool USessionManager::StartSessionOperation(ESessionOperation Operation)
{
	if (CurrentOperation != ESessionOperation::None)
	{
		return false;
	}

	CurrentOperation = Operation;

	return true;
}

void USessionManager::FinishSessionOperation()
{
	if (SessionInterface.IsValid() == true)
	{
		if (CreateSessionDelegateHandle.IsValid() == true)
		{
			SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(
				CreateSessionDelegateHandle);

			CreateSessionDelegateHandle.Reset();
		}

		if (FindSessionsDelegateHandle.IsValid() == true)
		{
			SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(
				FindSessionsDelegateHandle);

			FindSessionsDelegateHandle.Reset();
		}

		if (JoinSessionDelegateHandle.IsValid() == true)
		{
			SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(
				JoinSessionDelegateHandle);

			JoinSessionDelegateHandle.Reset();
		}

		if (DestroySessionDelegateHandle.IsValid() == true)
		{
			SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(
				DestroySessionDelegateHandle);

			DestroySessionDelegateHandle.Reset();
		}

		if (UpdateSessionDelegateHandle.IsValid() == true)
		{
			SessionInterface->ClearOnUpdateSessionCompleteDelegate_Handle(
				UpdateSessionDelegateHandle);

			UpdateSessionDelegateHandle.Reset();
		}
	}

	CurrentOperation = ESessionOperation::None;
}

bool USessionManager::CreateSession(int32 MaxPlayers, bool bIsPrivate, const FString& HostNickname)
{
	if (SessionInterface.IsValid() == false)
	{
		return false;
	}

	if (MaxPlayers <= 0)
	{
		return false;
	}

	if (HasNamedSession() == true)
	{
		return false;
	}

	if (StartSessionOperation(ESessionOperation::Create) == false)
	{
		return false;
	}

	FOnlineSessionSettings SessionSettings;

	SessionSettings.bIsLANMatch = false;

	SessionSettings.NumPublicConnections =
		bIsPrivate ? 0 : MaxPlayers;

	SessionSettings.NumPrivateConnections =
		bIsPrivate ? MaxPlayers : 0;

	SessionSettings.bShouldAdvertise = true;
	SessionSettings.bAllowJoinInProgress = true;
	SessionSettings.bAllowInvites = true;
	SessionSettings.bUsesPresence = true;
	SessionSettings.bUseLobbiesIfAvailable = true;

	// 비밀방도 방 코드로 검색되어야 하므로 공개 여부와 관계없이 검색 가능한 로비로 생성
	// (bAllowInvites && !bAllowJoinViaPresence 조합은 Steam에서 검색되지 않는 Private 로비가 됨)
	SessionSettings.bAllowJoinViaPresence = true;

	// 게임 식별 값. 검색 시 이 값이 같은 로비만 받도록 필터로 사용
	SessionSettings.Set(
		SETTING_GAMEID,
		GetGameId(),
		EOnlineDataAdvertisementType::ViaOnlineService);

	// 방 코드 생성. ViaOnlineService로 지정해야 Steam 로비 데이터에 올라가 검색 필터에 걸림
	const FString RoomCode = NARoomCodeRule::Generate();

	SessionSettings.Set(
		SETTING_ROOMCODE,
		RoomCode,
		EOnlineDataAdvertisementType::ViaOnlineService);

	// 방장 닉네임. Steam 프로필 이름 대신 게임 닉네임을 방 목록에 표시하기 위해 사용
	// 한글 등이 깨지지 않도록 Base64로 인코딩해 저장 (GetHostNickname으로 복원)
	SessionSettings.Set(
		SETTING_HOSTNICKNAME,
		NALobbyStringCodec::Encode(HostNickname),
		EOnlineDataAdvertisementType::ViaOnlineService);

	CreateSessionDelegateHandle =
		SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(
			FOnCreateSessionCompleteDelegate::CreateUObject(
				this,
				&USessionManager::HandleCreateSessionComplete));

	const bool bStarted = SessionInterface->CreateSession(
		0,
		NAME_GameSession,
		SessionSettings);

	if (bStarted == false)
	{
		FinishSessionOperation();
		return false;
	}

	return true;
}

bool USessionManager::FindSessions()
{
	UE_LOG(LogTemp, Warning, TEXT("[SessionManager] FindSessions Called"));

	return StartFindSessions(FString());
}

bool USessionManager::FindSessionsByRoomCode(const FString& RoomCode)
{
	UE_LOG(LogTemp, Warning, TEXT("[SessionManager] FindSessionsByRoomCode Called: %s"), *RoomCode);

	if (NARoomCodeRule::IsValidCode(RoomCode) == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SessionManager] Invalid room code."));

		return false;
	}

	return StartFindSessions(RoomCode);
}

FString USessionManager::GetGameId()
{
	return FApp::GetProjectName();
}

bool USessionManager::GetHostNickname(const FOnlineSessionSettings& Settings, FString& OutHostNickname)
{
	OutHostNickname.Reset();

	FString EncodedHostNickname;

	if (Settings.Get(SETTING_HOSTNICKNAME, EncodedHostNickname) == false)
	{
		return false;
	}

	return NALobbyStringCodec::Decode(EncodedHostNickname, OutHostNickname);
}

bool USessionManager::StartFindSessions(const FString& RoomCode)
{
	if (SessionInterface.IsValid() == false)
	{
		UE_LOG(LogTemp, Error, TEXT("[SessionManager] SessionInterface is invalid."));

		return false;
	}

	if (StartSessionOperation(ESessionOperation::Find) == false)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[SessionManager] Another session operation is in progress."));

		return false;
	}

	SessionSearch = MakeShared<FOnlineSessionSearch>();

	SessionSearch->MaxSearchResults = 100;
	SessionSearch->bIsLanQuery = false;

	SessionSearch->QuerySettings.Set(
		SEARCH_LOBBIES,
		true,
		EOnlineComparisonOp::Equals);

	// 이 게임의 로비만 Steam 서버에서 걸러서 받음 (다른 게임 로비가 검색 결과 수를 차지하지 않도록)
	SessionSearch->QuerySettings.Set(
		SETTING_GAMEID,
		GetGameId(),
		EOnlineComparisonOp::Equals);

	// 방 코드가 같은 로비만 Steam 서버에서 걸러서 받음
	if (RoomCode.IsEmpty() == false)
	{
		SessionSearch->QuerySettings.Set(
			SETTING_ROOMCODE,
			RoomCode,
			EOnlineComparisonOp::Equals);
	}

	FindSessionsDelegateHandle =
		SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
			FOnFindSessionsCompleteDelegate::CreateUObject(
				this,
				&USessionManager::HandleFindSessionsComplete));

	const bool bStarted = SessionInterface->FindSessions(
		0,
		SessionSearch.ToSharedRef());

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[SessionManager] FindSessions Start Result: %s"),
		bStarted ? TEXT("true") : TEXT("false"));

	if (bStarted == false)
	{
		FinishSessionOperation();
		SessionSearch.Reset();
		return false;
	}

	return true;
}

bool USessionManager::JoinSession(
	const FOnlineSessionSearchResult& SearchResult,
	int32 ControllerId)
{
	if (SessionInterface.IsValid() == false)
	{
		return false;
	}

	if (SearchResult.IsValid() == false)
	{
		return false;
	}

	if (HasNamedSession() == true)
	{
		return false;
	}

	if (StartSessionOperation(ESessionOperation::Join) == false)
	{
		return false;
	}

	JoinSessionDelegateHandle =
		SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
			FOnJoinSessionCompleteDelegate::CreateUObject(
				this,
				&USessionManager::HandleJoinSessionComplete));

	FOnlineSessionSearchResult ModifiedSearchResult = SearchResult;
	ModifiedSearchResult.Session.SessionSettings.bUsesPresence = true;
	ModifiedSearchResult.Session.SessionSettings.bUseLobbiesIfAvailable = true;

	const bool bStarted = SessionInterface->JoinSession(
		ControllerId,
		NAME_GameSession,
		ModifiedSearchResult);

	if (bStarted == false)
	{
		FinishSessionOperation();
		return false;
	}

	return true;
}

bool USessionManager::DestroySession()
{
	if (SessionInterface.IsValid() == false)
	{
		return false;
	}

	if (HasNamedSession() == false)
	{
		OnDestroySessionComplete.Broadcast(NAME_GameSession, true);
		return true;
	}

	if (StartSessionOperation(ESessionOperation::Destroy) == false)
	{
		return false;
	}

	DestroySessionDelegateHandle =
		SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(
				this,
				&USessionManager::HandleDestroySessionComplete));

	const bool bStarted = SessionInterface->DestroySession(
		NAME_GameSession);

	if (bStarted == false)
	{
		FinishSessionOperation();
		return false;
	}

	return true;
}

bool USessionManager::GetResolvedConnectString(
	FName SessionName,
	FString& OutConnectString) const
{
	if (SessionInterface.IsValid() == false)
	{
		return false;
	}

	return SessionInterface->GetResolvedConnectString(
		SessionName,
		OutConnectString);
}

const TArray<FOnlineSessionSearchResult>&
USessionManager::GetSearchResults() const
{
	static const TArray<FOnlineSessionSearchResult> EmptyResults;

	if (SessionSearch.IsValid() == false)
	{
		return EmptyResults;
	}

	return SessionSearch->SearchResults;
}

bool USessionManager::HasNamedSession() const
{
	if (SessionInterface.IsValid() == false)
	{
		return false;
	}

	return SessionInterface->GetNamedSession(NAME_GameSession) != nullptr;
}

bool USessionManager::IsBusy() const
{
	return CurrentOperation != ESessionOperation::None;
}

FOnlineSessionSettings* USessionManager::GetSessionSettings() const
{
	if (SessionInterface.IsValid() == false)
	{
		return nullptr;
	}

	FNamedOnlineSession* NamedSession = SessionInterface->GetNamedSession(NAME_GameSession);

	if (NamedSession == nullptr)
	{
		return nullptr;
	}

	return &NamedSession->SessionSettings;
}

bool USessionManager::GetRoomCode(FString& OutRoomCode) const
{
	const FOnlineSessionSettings* SessionSettings = GetSessionSettings();

	if (SessionSettings == nullptr)
	{
		return false;
	}

	return SessionSettings->Get(SETTING_ROOMCODE, OutRoomCode);
}

bool USessionManager::UpdateSessionSettings(FOnlineSessionSettings& NewSettings)
{
	if (SessionInterface.IsValid() == false)
	{
		return false;
	}

	if (HasNamedSession() == false)
	{
		return false;
	}

	if (StartSessionOperation(ESessionOperation::Update) == false)
	{
		return false;
	}

	UpdateSessionDelegateHandle = SessionInterface->AddOnUpdateSessionCompleteDelegate_Handle(
		FOnUpdateSessionCompleteDelegate::CreateUObject(
			this,
			&USessionManager::HandleUpdateSessionComplete));

	const bool bStarted = SessionInterface->UpdateSession(
		NAME_GameSession,
		NewSettings,
		true);

	if (bStarted == false)
	{
		FinishSessionOperation();
		return false;
	}

	return true;
}

void USessionManager::HandleCreateSessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	FinishSessionOperation();

	OnCreateSessionComplete.Broadcast(
		SessionName,
		bWasSuccessful);
}

void USessionManager::HandleFindSessionsComplete(
	bool bWasSuccessful)
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[SessionManager] FindSessions Completed. Success: %s, Results: %d"),
		bWasSuccessful ? TEXT("true") : TEXT("false"),
		SessionSearch.IsValid() ? SessionSearch->SearchResults.Num() : 0);

	FinishSessionOperation();

	if (bWasSuccessful == false)
	{
		SessionSearch.Reset();
	}

	OnFindSessionsComplete.Broadcast(bWasSuccessful);
}

void USessionManager::HandleJoinSessionComplete(
	FName SessionName,
	EOnJoinSessionCompleteResult::Type Result)
{
	FinishSessionOperation();

	OnJoinSessionComplete.Broadcast(
		SessionName,
		Result);
}

void USessionManager::HandleDestroySessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	FinishSessionOperation();

	OnDestroySessionComplete.Broadcast(
		SessionName,
		bWasSuccessful);
}

void USessionManager::HandleUpdateSessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	FinishSessionOperation();

	OnUpdateSessionComplete.Broadcast(
		SessionName,
		bWasSuccessful);
}

void USessionManager::HandleSessionUserInviteAccepted(
	const bool bWasSuccessful,
	const int32 ControllerId,
	FUniqueNetIdPtr UserId,
	const FOnlineSessionSearchResult& InviteResult)
{
	OnSessionInviteAccepted.Broadcast(
		bWasSuccessful,
		ControllerId,
		UserId,
		InviteResult);
}
