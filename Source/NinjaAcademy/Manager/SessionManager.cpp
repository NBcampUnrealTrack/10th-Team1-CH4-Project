// Copyright OneBee Studios. All rights reserved.

#include "Manager/SessionManager.h"

#include "OnlineSubsystem.h"

#include "GameFramework/PlayerController.h"
#include "Online/OnlineSessionNames.h"

void USessionManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	InitializeSessionInterface();
}

void USessionManager::Deinitialize()
{
	ClearSessionDelegates();

	SessionSearch.Reset();
	SessionInterface.Reset();

	CurrentOperation = ESessionOperation::None;

	Super::Deinitialize();
}

void USessionManager::InitializeSessionInterface()
{
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (OnlineSubsystem == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("OnlineSubsystem is invalid."));
		return;
	}

	GEngine->AddOnScreenDebugMessage(
		-1, 5.0f, FColor::Cyan,
		FString::Printf(
			TEXT("[Session] OnlineSubsystem: %s"),
			*OnlineSubsystem->GetSubsystemName().ToString()));

	SessionInterface = OnlineSubsystem->GetSessionInterface();

	if (SessionInterface.IsValid() == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionInterface is invalid."));
	}
}

bool USessionManager::StartSessionOperation(ESessionOperation Operation)
{
	if (CurrentOperation != ESessionOperation::None)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Another session operation is in progress."));

		return false;
	}

	CurrentOperation = Operation;
	return true;
}

void USessionManager::FinishSessionOperation()
{
	ClearSessionDelegates();

	CurrentOperation = ESessionOperation::None;
}

void USessionManager::ClearSessionDelegates()
{
	if (SessionInterface.IsValid() == false)
	{
		return;
	}

	if (CreateSessionCompleteHandle.IsValid())
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(
			CreateSessionCompleteHandle);

		CreateSessionCompleteHandle.Reset();
	}

	if (FindSessionsCompleteHandle.IsValid())
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(
			FindSessionsCompleteHandle);

		FindSessionsCompleteHandle.Reset();
	}

	if (JoinSessionCompleteHandle.IsValid())
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(
			JoinSessionCompleteHandle);

		JoinSessionCompleteHandle.Reset();
	}

	if (DestroySessionCompleteHandle.IsValid())
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(
			DestroySessionCompleteHandle);

		DestroySessionCompleteHandle.Reset();
	}
}

void USessionManager::CreateSession(
	int32 MaxPlayers,
	bool bIsPrivate)
{
	if (SessionInterface.IsValid() == false)
	{
		OnCreateSessionComplete.Broadcast(NAME_GameSession, false);
		return;
	}

	if (SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("A session already exists."));

		OnCreateSessionComplete.Broadcast(NAME_GameSession, false);
		return;
	}

	if (MaxPlayers <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid maximum player count."));

		OnCreateSessionComplete.Broadcast(NAME_GameSession, false);
		return;
	}

	if (StartSessionOperation(ESessionOperation::Create) == false)
	{
		OnCreateSessionComplete.Broadcast(NAME_GameSession, false);
		return;
	}

	FOnlineSessionSettings SessionSettings;

	SessionSettings.bIsLANMatch = false;

	// 공개 및 비공개 슬롯 설정
	SessionSettings.NumPublicConnections = bIsPrivate ? 0 : MaxPlayers;
	SessionSettings.NumPrivateConnections = bIsPrivate ? MaxPlayers : 0;

	SessionSettings.bShouldAdvertise = true;
	SessionSettings.bAllowJoinInProgress = true;
	SessionSettings.bAllowInvites = true;

	// Steam Lobby 및 Presence 기능 사용
	SessionSettings.bUsesPresence = true;
	SessionSettings.bUseLobbiesIfAvailable = true;
	SessionSettings.bAllowJoinViaPresence = !bIsPrivate;

	CreateSessionCompleteHandle =
		SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(
			FOnCreateSessionCompleteDelegate::CreateUObject(
				this,
				&ThisClass::HandleCreateSessionComplete));

	const bool bStarted = SessionInterface->CreateSession(
		0,
		NAME_GameSession,
		SessionSettings);

	if (bStarted == false)
	{
		FinishSessionOperation();

		OnCreateSessionComplete.Broadcast(NAME_GameSession, false);
	}
}

void USessionManager::FindSessions()
{
	if (SessionInterface.IsValid() == false)
	{
		OnFindSessionsComplete.Broadcast(false);
		return;
	}

	if (StartSessionOperation(ESessionOperation::Find) == false)
	{
		OnFindSessionsComplete.Broadcast(false);
		return;
	}

	SessionSearch = MakeShared<FOnlineSessionSearch>();

	SessionSearch->MaxSearchResults = 100;
	SessionSearch->bIsLanQuery = false;

	// Steam Lobby 검색
	SessionSearch->QuerySettings.Set(
		SEARCH_LOBBIES,
		true,
		EOnlineComparisonOp::Equals);

	FindSessionsCompleteHandle =
		SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
			FOnFindSessionsCompleteDelegate::CreateUObject(
				this,
				&ThisClass::HandleFindSessionsComplete));

	const bool bStarted = SessionInterface->FindSessions(
		0,
		SessionSearch.ToSharedRef());

	if (bStarted == false)
	{
		FinishSessionOperation();
		SessionSearch.Reset();

		OnFindSessionsComplete.Broadcast(false);
	}
}

void USessionManager::JoinSession(
	const FOnlineSessionSearchResult& SearchResult,
	int32 ControllerId)
{
	if (SessionInterface.IsValid() == false)
	{
		OnJoinSessionComplete.Broadcast(
			NAME_GameSession,
			EOnJoinSessionCompleteResult::UnknownError);

		return;
	}

	if (SearchResult.IsValid() == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid session search result."));

		OnJoinSessionComplete.Broadcast(
			NAME_GameSession,
			EOnJoinSessionCompleteResult::UnknownError);

		return;
	}

	if (SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("A session already exists."));

		OnJoinSessionComplete.Broadcast(
			NAME_GameSession,
			EOnJoinSessionCompleteResult::AlreadyInSession);

		return;
	}

	if (StartSessionOperation(ESessionOperation::Join) == false)
	{
		OnJoinSessionComplete.Broadcast(
			NAME_GameSession,
			EOnJoinSessionCompleteResult::UnknownError);

		return;
	}

	JoinSessionCompleteHandle =
		SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
			FOnJoinSessionCompleteDelegate::CreateUObject(
				this,
				&ThisClass::HandleJoinSessionComplete));

	const bool bStarted = SessionInterface->JoinSession(
		ControllerId,
		NAME_GameSession,
		SearchResult);

	if (bStarted == false)
	{
		FinishSessionOperation();

		OnJoinSessionComplete.Broadcast(
			NAME_GameSession,
			EOnJoinSessionCompleteResult::UnknownError);
	}
}

void USessionManager::DestroySession()
{
	if (SessionInterface.IsValid() == false)
	{
		OnDestroySessionComplete.Broadcast(NAME_GameSession, false);
		return;
	}

	if (SessionInterface->GetNamedSession(NAME_GameSession) == nullptr)
	{
		OnDestroySessionComplete.Broadcast(NAME_GameSession, true);
		return;
	}

	if (StartSessionOperation(ESessionOperation::Destroy) == false)
	{
		OnDestroySessionComplete.Broadcast(NAME_GameSession, false);
		return;
	}

	DestroySessionCompleteHandle =
		SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(
				this,
				&ThisClass::HandleDestroySessionComplete));

	const bool bStarted = SessionInterface->DestroySession(NAME_GameSession);

	if (bStarted == false)
	{
		FinishSessionOperation();

		OnDestroySessionComplete.Broadcast(NAME_GameSession, false);
	}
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

void USessionManager::HandleCreateSessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	FinishSessionOperation();

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.0f,
		bWasSuccessful ? FColor::Green : FColor::Red,
		bWasSuccessful
			? TEXT("[Session] Steam 세션 생성 성공")
			: TEXT("[Session] Steam 세션 생성 실패"));

	if (bWasSuccessful == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create session."));
	}

	// 세션 생성 결과 전달
	// 실제 로비 맵 이동은 GameInstance에서 처리
	OnCreateSessionComplete.Broadcast(SessionName, bWasSuccessful);
}

void USessionManager::HandleFindSessionsComplete(bool bWasSuccessful)
{
	FinishSessionOperation();

	if (bWasSuccessful == false || SessionSearch.IsValid() == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("FindSessions failed."));

		SessionSearch.Reset();

		OnFindSessionsComplete.Broadcast(false);
		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("FindSessions completed. Result Count: %d"),
		SessionSearch->SearchResults.Num());

	OnFindSessionsComplete.Broadcast(true);
}

void USessionManager::HandleJoinSessionComplete(
	FName SessionName,
	EOnJoinSessionCompleteResult::Type Result)
{
	FinishSessionOperation();

	OnJoinSessionComplete.Broadcast(SessionName, Result);
}

void USessionManager::HandleDestroySessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	FinishSessionOperation();

	OnDestroySessionComplete.Broadcast(SessionName, bWasSuccessful);
}
