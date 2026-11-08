// Copyright OneBee Studios. All rights reserved.

#include "Manager/SessionManager.h"

#include "OnlineSubsystem.h"

#include "Engine/Engine.h"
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

bool USessionManager::CreateSession(int32 MaxPlayers, bool bIsPrivate)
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
	SessionSettings.bAllowJoinViaPresence = !bIsPrivate;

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
