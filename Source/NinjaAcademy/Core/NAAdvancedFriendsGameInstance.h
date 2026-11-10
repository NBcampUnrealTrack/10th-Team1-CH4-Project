// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "AdvancedFriendsGameInstance.h"
#include "CoreMinimal.h"
#include "OnlineSessionSettings.h"

#include "Interfaces/OnlineSessionInterface.h"

#include "NAAdvancedFriendsGameInstance.generated.h"

class UMapDataAsset;
class USessionManager;
class UWorld;
enum class EGameMapType : uint8;

UCLASS()
class NINJAACADEMY_API UNAAdvancedFriendsGameInstance : public UAdvancedFriendsGameInstance
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UMapDataAsset> MapDataAsset;

public:
	UNAAdvancedFriendsGameInstance(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void Init() override;
	virtual void Shutdown() override;

public:
	// 세션 생성 요청
	UFUNCTION(BlueprintCallable, Category = "Session")
	void CreateGameSession(int32 MaxPlayers, bool bIsPrivate);

	// 세션 검색 요청
	UFUNCTION(BlueprintCallable, Category = "Session")
	void FindGameSessions();

	// 세션 참가 요청
	void JoinGameSession(
		const FOnlineSessionSearchResult& SearchResult,
		int32 ControllerId = 0);

	// 세션 제거 요청
	UFUNCTION(BlueprintCallable, Category = "Session")
	void LeaveGameSession();

private:
	// 세션 생성 완료
	void HandleCreateSessionComplete(
		FName SessionName,
		bool bWasSuccessful);

	// 세션 검색 완료
	void HandleFindSessionsComplete(
		bool bWasSuccessful);

	// 세션 참가 완료
	void HandleJoinSessionComplete(
		FName SessionName,
		EOnJoinSessionCompleteResult::Type Result);

	// 세션 제거 완료
	void HandleDestroySessionComplete(
		FName SessionName,
		bool bWasSuccessful);

	// Steam 초대 수락
	void HandleSessionInviteAccepted(
		const bool bWasSuccessful,
		const int32 ControllerId,
		FUniqueNetIdPtr UserId,
		const FOnlineSessionSearchResult& InviteResult);

	/* Event Handlers */
protected:
	UFUNCTION()
	void HandleNetworkFailure(
		UWorld* World,
		UNetDriver* NetDriver,
		ENetworkFailure::Type FailureType,
		const FString& ErrorString);

	UFUNCTION()
	void HandleJoinInProgressAllowedChanged(bool bIsAllowed);

private:
	// 초대받은 세션 참가 처리
	void JoinPendingInviteSession();

	// 대기 중인 초대 정보 초기화
	void ClearPendingInvite();

public:
	// 메인 메뉴 맵 복귀
	void ReturnToMainMenu();

	// 로비 맵 호스트
	void HostLobby();

	// 로비 맵 복귀
	void TravelToLobby();

	// 게임 맵 이동
	void TravelToGame(EGameMapType GameMapType);

private:
	// 서버 맵 전환
	void ServerTravelToMap(const TSoftObjectPtr<UWorld>& Map);

	// 클라이언트 맵 이동
	void TravelToSession(const FName& SessionName);

private:
	// 세션 관리 서브시스템
	UPROPERTY()
	TObjectPtr<USessionManager> SessionManager;

	// 메인 메뉴 이동 대기 여부
	bool bShouldTravelToMainMenu = false;

	// 세션 나가기 진행 여부
	bool bIsLeavingSession = false;

	// 초대받은 세션 정보
	FOnlineSessionSearchResult PendingInviteResult;

	// 초대를 수락한 로컬 플레이어 ID
	int32 PendingInviteControllerId = 0;

	// 초대받은 세션 참가 대기 여부
	bool bPendingInviteJoin = false;
};
