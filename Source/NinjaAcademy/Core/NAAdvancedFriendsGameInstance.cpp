
// Copyright OneBee Studios. All rights reserved.

#include "Core/NAAdvancedFriendsGameInstance.h"

#include "OnlineSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/SessionManager.h"
#include "Online/OnlineSessionNames.h"

UNAAdvancedFriendsGameInstance::UNAAdvancedFriendsGameInstance(
	const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 부모 클래스의 자동 초대 참가 및 맵 이동 비활성화
	bAutoJoinSessionOnAcceptedUserInviteReceived = false;
	bAutoTravelOnAcceptedUserInviteReceived = false;
}

void UNAAdvancedFriendsGameInstance::Init()
{
	Super::Init();

	// SessionManager 가져오기
	SessionManager = GetSubsystem<USessionManager>();

	if (IsValid(SessionManager) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionManager is invalid."));
		return;
	}

	// 세션 작업 완료 이벤트 바인딩
	SessionManager->OnCreateSessionComplete.AddUObject(
		this,
		&ThisClass::HandleCreateSessionComplete);

	SessionManager->OnFindSessionsComplete.AddUObject(
		this, &ThisClass::HandleFindSessionsComplete);

	SessionManager->OnJoinSessionComplete.AddUObject(
		this,
		&ThisClass::HandleJoinSessionComplete);

	SessionManager->OnDestroySessionComplete.AddUObject(
		this,
		&ThisClass::HandleDestroySessionComplete);

	// OnlineSubsystem 가져오기
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (OnlineSubsystem == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("OnlineSubsystem is invalid."));
		return;
	}

	SessionInterface = OnlineSubsystem->GetSessionInterface();

	if (SessionInterface.IsValid() == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionInterface is invalid."));
		return;
	}

	// Steam 초대 수락 델리게이트 등록
	SessionInviteAcceptedDelegate =
		FOnSessionUserInviteAcceptedDelegate::CreateUObject(
			this,
			&ThisClass::HandleSessionInviteAccepted);

	SessionInviteAcceptedDelegateHandle =
		SessionInterface->AddOnSessionUserInviteAcceptedDelegate_Handle(
			SessionInviteAcceptedDelegate);
}

void UNAAdvancedFriendsGameInstance::Shutdown()
{
	// Steam 초대 수락 델리게이트 해제
	if (SessionInterface.IsValid() == true &&
		SessionInviteAcceptedDelegateHandle.IsValid() == true)
	{
		SessionInterface->ClearOnSessionUserInviteAcceptedDelegate_Handle(
			SessionInviteAcceptedDelegateHandle);

		SessionInviteAcceptedDelegateHandle.Reset();
	}

	// 세션 작업 완료 이벤트 해제
	if (IsValid(SessionManager) == true)
	{
		SessionManager->OnCreateSessionComplete.RemoveAll(this);
		SessionManager->OnFindSessionsComplete.RemoveAll(this);
		SessionManager->OnJoinSessionComplete.RemoveAll(this);
		SessionManager->OnDestroySessionComplete.RemoveAll(this);
	}

	SessionInterface.Reset();
	SessionManager = nullptr;

	Super::Shutdown();
}

void UNAAdvancedFriendsGameInstance::CreateGameSession(
	int32 MaxPlayers,
	bool bIsPrivate)
{
	if (IsValid(SessionManager) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionManager is invalid."));
		return;
	}

	if (LobbyMap.IsNull() == true)
	{
		UE_LOG(LogTemp, Error, TEXT("Lobby map is not assigned."));
		return;
	}

	SessionManager->CreateSession(MaxPlayers, bIsPrivate);
}

void UNAAdvancedFriendsGameInstance::FindGameSessions()
{
	if (IsValid(SessionManager) == false)
	{
		GEngine->AddOnScreenDebugMessage(
			-1, 5.0f, FColor::Red,
			TEXT("[GameInstance] 세션 검색 실패 - SessionManager가 유효하지 않습니다."));
		return;
	}

	SessionManager->FindSessions();
}

void UNAAdvancedFriendsGameInstance::JoinGameSession(
	const FOnlineSessionSearchResult& SearchResult)
{
	if (IsValid(SessionManager) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionManager is invalid."));
		return;
	}

	if (SearchResult.IsValid() == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("Search result is invalid."));
		return;
	}

	SessionManager->JoinSession(SearchResult);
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
			? TEXT("[GameInstance] 세션 생성 성공!")
			: TEXT("[GameInstance] 세션 생성 실패!"));

	if (bWasSuccessful == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create session."));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("Session created successfully."));

	TravelToLobby();
}

void UNAAdvancedFriendsGameInstance::HandleFindSessionsComplete(
	bool bWasSuccessful)
{
	GEngine->AddOnScreenDebugMessage(
		-1, 5.0f,
		bWasSuccessful ? FColor::Green : FColor::Red,
		bWasSuccessful
			? TEXT("[GameInstance] 세션 검색 완료")
			: TEXT("[GameInstance] 세션 검색 실패"));

	if (bWasSuccessful == false)
	{
		return;
	}

	const TArray<FOnlineSessionSearchResult>& SearchResults =
		SessionManager->GetSearchResults();

	GEngine->AddOnScreenDebugMessage(
		-1, 5.0f, FColor::Cyan,
		FString::Printf(
			TEXT("[GameInstance] 검색된 세션 수: %d"),
			SearchResults.Num()));

	if (SearchResults.IsEmpty())
	{
		GEngine->AddOnScreenDebugMessage(
			-1, 5.0f, FColor::Yellow,
			TEXT("[GameInstance] 참가 가능한 세션이 없습니다."));
		return;
	}

	JoinGameSession(SearchResults[0]);
}

void UNAAdvancedFriendsGameInstance::HandleJoinSessionComplete(
	FName SessionName,
	EOnJoinSessionCompleteResult::Type Result)
{
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to join session. Result: %d"),
			static_cast<int32>(Result));

		return;
	}

	if (SessionInterface.IsValid() == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionInterface is invalid."));
		return;
	}

	// 호스트 접속 주소 가져오기
	FString ConnectString;

	const bool bHasConnectString =
		SessionInterface->GetResolvedConnectString(
			SessionName,
			ConnectString);

	if (bHasConnectString == false || ConnectString.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to resolve connect string."));
		return;
	}

	// 로컬 플레이어 컨트롤러 가져오기
	APlayerController* PlayerController =
		GetFirstLocalPlayerController();

	if (IsValid(PlayerController) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("PlayerController is invalid."));
		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Joining session. Connect String: %s"),
		*ConnectString);

	// 호스트에게 이동
	PlayerController->ClientTravel(
		ConnectString,
		TRAVEL_Absolute);
}

void UNAAdvancedFriendsGameInstance::HandleDestroySessionComplete(
	FName SessionName,
	bool bWasSuccessful)
{
	// 초대 수락으로 인한 세션 제거가 아니라면 무시
	if (bPendingInviteJoin == false)
	{
		return;
	}

	if (bWasSuccessful == false)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to destroy existing session before joining invite."));

		ClearPendingInvite();
		return;
	}

	// 기존 세션 제거 완료 후 초대받은 세션 참가
	JoinPendingInviteSession();
}

void UNAAdvancedFriendsGameInstance::HandleSessionInviteAccepted(
	const bool bWasSuccessful,
	const int32 ControllerId,
	FUniqueNetIdPtr UserId,
	const FOnlineSessionSearchResult& InviteResult)
{
	UE_LOG(
		LogTemp,
		Log,
		TEXT("Session Invite Accepted: Success=%d, ControllerId=%d, Valid=%d"),
		bWasSuccessful,
		ControllerId,
		InviteResult.IsValid());

	if (bWasSuccessful == false || InviteResult.IsValid() == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid or failed session invite."));
		return;
	}

	if (IsValid(SessionManager) == false ||
		SessionInterface.IsValid() == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionManager or SessionInterface is invalid."));
		return;
	}

	if (bPendingInviteJoin == true)
	{
		UE_LOG(LogTemp, Warning, TEXT("An invite join is already pending."));
		return;
	}

	// 초대받은 세션 정보 보관
	PendingInviteResult = InviteResult;
	PendingInviteControllerId = ControllerId;
	bPendingInviteJoin = true;

	UE_LOG(LogTemp, Log, TEXT("Session invite accepted."));

	// 기존 세션이 있다면 제거 후 참가
	if (SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		SessionManager->DestroySession();
	}
	else
	{
		// 기존 세션이 없다면 바로 참가
		JoinPendingInviteSession();
	}
}

void UNAAdvancedFriendsGameInstance::JoinPendingInviteSession()
{
	if (bPendingInviteJoin == false)
	{
		return;
	}

	if (PendingInviteResult.IsValid() == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("Pending invite result is invalid."));

		ClearPendingInvite();
		return;
	}

	if (IsValid(SessionManager) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("SessionManager is invalid."));

		ClearPendingInvite();
		return;
	}

	// 보관한 초대 정보 복사
	const FOnlineSessionSearchResult InviteResult = PendingInviteResult;
	const int32 ControllerId = PendingInviteControllerId;

	// 대기 상태 초기화
	ClearPendingInvite();

	// 초대받은 세션 참가
	SessionManager->JoinSession(
		InviteResult,
		ControllerId);
}

void UNAAdvancedFriendsGameInstance::ClearPendingInvite()
{
	bPendingInviteJoin = false;
	PendingInviteResult = FOnlineSessionSearchResult();
	PendingInviteControllerId = 0;
}

void UNAAdvancedFriendsGameInstance::TravelToLobby()
{
	if (LobbyMap.IsNull() == true)
	{
		UE_LOG(LogTemp, Error, TEXT("Lobby map is not assigned."));
		return;
	}

	const FString MapPath =
		LobbyMap.ToSoftObjectPath().GetLongPackageName();

	if (MapPath.IsEmpty() == true)
	{
		UE_LOG(LogTemp, Error, TEXT("Lobby map path is invalid."));
		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Traveling to lobby map: %s"),
		*MapPath);

	UGameplayStatics::OpenLevel(
		this,
		FName(*MapPath),
		true,
		TEXT("listen"));
}
