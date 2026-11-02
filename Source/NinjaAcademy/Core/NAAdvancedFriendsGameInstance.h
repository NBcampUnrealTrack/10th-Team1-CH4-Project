// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "AdvancedFriendsGameInstance.h"
#include "CoreMinimal.h"

#include "Interfaces/OnlineSessionInterface.h"

#include "NAAdvancedFriendsGameInstance.generated.h"

UCLASS()
class NINJAACADEMY_API UNAAdvancedFriendsGameInstance : public UAdvancedFriendsGameInstance
{
	GENERATED_BODY()

protected:
	// 로비 맵
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Maps")
	TSoftObjectPtr<UWorld> LobbyMap;

	// 세션 관리 서브시스템
	UPROPERTY()
	TObjectPtr<class USessionManager> SessionManager;

	// OnlineSubsystem 세션 인터페이스
	IOnlineSessionPtr SessionInterface;

	// Steam 초대 수락 델리게이트
	FOnSessionUserInviteAcceptedDelegate SessionInviteAcceptedDelegate;
	FDelegateHandle SessionInviteAcceptedDelegateHandle;

	// 초대받은 세션 정보
	FOnlineSessionSearchResult PendingInviteResult;

	// 초대받은 세션의 로컬 플레이어 Controller ID
	int32 PendingInviteControllerId = 0;

	// 초대받은 세션 참가 대기 여부
	bool bPendingInviteJoin = false;

public:
	UNAAdvancedFriendsGameInstance(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void Init() override;
	virtual void Shutdown() override;

public:
	// 세션 생성 요청
	UFUNCTION(BlueprintCallable, Category = "Session")
	void CreateGameSession(int32 MaxPlayers, bool bIsPrivate = false);

	// 세션 검색 시작
	UFUNCTION(BlueprintCallable, Category = "Session")
	void FindGameSessions();

	// 세션 참가 요청
	void JoinGameSession(const FOnlineSessionSearchResult& SearchResult);

protected:
	// 세션 생성 완료
	void HandleCreateSessionComplete(
		FName SessionName,
		bool bWasSuccessful);

protected:
	// 세션 검색 완료 콜백
	void HandleFindSessionsComplete(bool bWasSuccessful);

	// 세션 참가 완료
	void HandleJoinSessionComplete(
		FName SessionName,
		EOnJoinSessionCompleteResult::Type Result);

	// 세션 파괴 완료
	void HandleDestroySessionComplete(
		FName SessionName,
		bool bWasSuccessful);

	// Steam 초대 수락
	void HandleSessionInviteAccepted(
		const bool bWasSuccessful,
		const int32 ControllerId,
		FUniqueNetIdPtr UserId,
		const FOnlineSessionSearchResult& InviteResult);

	// 초대받은 세션 참가 처리
	void JoinPendingInviteSession();

	// 초대 참가 대기 정보 초기화
	void ClearPendingInvite();

	// 로비 맵 이동
	void TravelToLobby();
};
