// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "AdvancedFriendsGameInstance.h"
#include "CoreMinimal.h"
#include "OnlineSessionSettings.h"

#include "Data/Struct/RoomInfo.h"
#include "Interfaces/OnlineSessionInterface.h"

#include "NAAdvancedFriendsGameInstance.generated.h"

class UMapDataAsset;
class UNAUIDataAsset;
class USessionManager;
class UWorld;
enum class EGameMapType : uint8;

// 방 목록 갱신 완료
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnRoomListUpdated,
	bool // 검색 성공 여부
);

UCLASS()
class NINJAACADEMY_API UNAAdvancedFriendsGameInstance : public UAdvancedFriendsGameInstance
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UMapDataAsset> MapDataAsset;

	// UI 위젯 클래스 목록
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UNAUIDataAsset> UIDataAsset;

public:
	UNAAdvancedFriendsGameInstance(const FObjectInitializer& ObjectInitializer);

	FORCEINLINE const UNAUIDataAsset* GetUIDataAsset() const { return UIDataAsset; }

	FORCEINLINE const UMapDataAsset* GetMapDataAsset() const { return MapDataAsset; }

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

	// 방 코드로 세션 참가 요청
	UFUNCTION(BlueprintCallable, Category = "Session")
	void JoinGameSessionByRoomCode(const FString& RoomCode);

	// 세션 제거 요청
	UFUNCTION(BlueprintCallable, Category = "Session")
	void LeaveGameSession();

	// 방 목록 반환 (마지막 방 목록 검색 결과 중 참가 가능한 공개방만, 인원이 많은 순)
	const TArray<FRoomInfo>& GetRoomList() const;

public:
	// 방 목록 갱신 완료 이벤트 (FindGameSessions 결과)
	FOnRoomListUpdated OnRoomListUpdated;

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

	// 방 코드 검색 결과 중 방 코드가 일치하는 세션에 참가
	void JoinRoomCodeSearchResult(
		const FString& RoomCode,
		const TArray<FOnlineSessionSearchResult>& SearchResults);

	// 검색 결과로 방 목록 갱신 (비밀방, 꽉 찬 방, 게임 중인 방 제외)
	void UpdateRoomList(
		const TArray<FOnlineSessionSearchResult>& SearchResults);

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

	// 방 코드 검색 결과로 참가 대기 여부
	bool bPendingRoomCodeJoin = false;

	// 검색 중인 방 코드
	FString PendingRoomCode;

	// 방 목록 (마지막 방 목록 검색 결과)
	TArray<FRoomInfo> RoomList;
};
