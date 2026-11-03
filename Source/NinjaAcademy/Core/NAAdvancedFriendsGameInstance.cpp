// Copyright OneBee Studios. All rights reserved.

#include "NAAdvancedFriendsGameInstance.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/SessionManager.h"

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

	SessionManager = GetSubsystem<USessionManager>();

	if (IsValid(SessionManager) == false)
	{
		return;
	}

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

void UNAAdvancedFriendsGameInstance::Shutdown()
{
	if (IsValid(SessionManager) == true)
	{
		SessionManager->OnCreateSessionComplete.RemoveAll(this);
		SessionManager->OnFindSessionsComplete.RemoveAll(this);
		SessionManager->OnJoinSessionComplete.RemoveAll(this);
		SessionManager->OnDestroySessionComplete.RemoveAll(this);
		SessionManager->OnSessionInviteAccepted.RemoveAll(this);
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

	if (LobbyMap.IsNull() == true)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] LobbyMap is not assigned."));
		}

		return;
	}

	// 기존 세션이 남아 있는지 확인
	if (SessionManager->HasNamedSession() == true)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] Existing session detected."));
		}

		return;
	}

	if (SessionManager->CreateSession(MaxPlayers, bIsPrivate) == false)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] CreateSession request failed."));
		}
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
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] FindSessions request failed."));
		}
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
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] JoinSession request failed."));
		}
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
		TravelToMainMenu();
		return;
	}

	bShouldTravelToMainMenu = true;
	bShouldTravelToMainMenu = true;

	if (SessionManager->DestroySession() == false)
	{
		bShouldTravelToMainMenu = false;
		bShouldTravelToMainMenu = false;

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] Leave session request failed."));
		}
	}
}

void UNAAdvancedFriendsGameInstance::HandleCreateSessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			bWasSuccessful ? FColor::Green : FColor::Red,
			bWasSuccessful
				? TEXT("[Session] CreateSession succeeded.")
				: TEXT("[Session] CreateSession failed."));
	}

	if (bWasSuccessful == false)
	{
		return;
	}

	TravelToLobby();
}

void UNAAdvancedFriendsGameInstance::HandleFindSessionsComplete(
	bool bWasSuccessful)
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			bWasSuccessful ? FColor::Green : FColor::Red,
			bWasSuccessful
				? TEXT("[Session] FindSessions completed.")
				: TEXT("[Session] FindSessions failed."));
	}

	if (bWasSuccessful == false)
	{
		return;
	}

	if (IsValid(SessionManager) == false)
	{
		return;
	}

	const TArray<FOnlineSessionSearchResult>& SearchResults =
		SessionManager->GetSearchResults();

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Cyan,
			FString::Printf(
				TEXT("[Session] Search Results: %d"),
				SearchResults.Num()));
	}

	if (SearchResults.IsEmpty() == true)
	{
		return;
	}

	// TODO: UI에 연결하여 SearchResults를 표시하기
}

void UNAAdvancedFriendsGameInstance::HandleJoinSessionComplete(
	FName SessionName,
	EOnJoinSessionCompleteResult::Type Result)
{
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] JoinSession failed."));
		}

		if (bPendingInviteJoin == true)
		{
			ClearPendingInvite();
		}

		return;
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Green,
			TEXT("[Session] JoinSession succeeded."));
	}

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
	UE_LOG(LogTemp, Warning,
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
			TravelToMainMenu();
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
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Red,
				TEXT("[Session] Invite acceptance failed."));
		}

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

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Green,
			TEXT("[Session] Invite accepted."));
	}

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

void UNAAdvancedFriendsGameInstance::TravelToMainMenu()
{
	if (MainMenuMap.IsNull() == true)
	{
		UE_LOG(LogTemp, Error,
			   TEXT("[Session] MainMenuMap is not assigned."));

		return;
	}

	const FString MapPath =
		MainMenuMap.ToSoftObjectPath().GetLongPackageName();

	if (MapPath.IsEmpty() == true)
	{
		return;
	}

	UGameplayStatics::OpenLevel(
		this,
		FName(*MapPath));
}

void UNAAdvancedFriendsGameInstance::TravelToLobby()
{
	if (LobbyMap.IsNull() == true)
	{
		return;
	}

	const FString MapPath =
		LobbyMap.ToSoftObjectPath().GetLongPackageName();

	if (MapPath.IsEmpty() == true)
	{
		return;
	}

	UGameplayStatics::OpenLevel(
		this,
		FName(*MapPath),
		true,
		TEXT("listen"));
}

void UNAAdvancedFriendsGameInstance::TravelToSession(
	FName SessionName)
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

	UE_LOG(LogTemp, Warning,
		   TEXT("[Session] ClientTravel Called"));

	PlayerController->ClientTravel(
		ConnectString,
		TRAVEL_Absolute);
}
