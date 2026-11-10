// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineSessionSettings.h"

#include "Interfaces/OnlineSessionInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "SessionManager.generated.h"

class IOnlineSession;

UENUM()
enum class ESessionOperation : uint8
{
	None,
	Create,
	Find,
	Join,
	Destroy,
	Update,
};

// 세션 생성 완료
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnCreateSessionComplete,
	FName,
	bool);

// 세션 검색 완료
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnFindSessionsComplete,
	bool);

// 세션 참가 완료
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnJoinSessionComplete,
	FName,
	EOnJoinSessionCompleteResult::Type);

// 세션 제거 완료
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnDestroySessionComplete,
	FName,
	bool);

// 세션 설정 업데이트 완료
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnUpdateSessionComplete,
	FName,
	bool);

// 세션 초대 수락
DECLARE_MULTICAST_DELEGATE_FourParams(
	FOnSessionInviteAccepted,
	bool,
	int32,
	FUniqueNetIdPtr,
	const FOnlineSessionSearchResult&);

UCLASS()
class NINJAACADEMY_API USessionManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

public:
	// 세션 생성
	bool CreateSession(int32 MaxPlayers, bool bIsPrivate);

	// 세션 검색
	bool FindSessions();

	// 세션 참가
	bool JoinSession(
		const FOnlineSessionSearchResult& SearchResult,
		int32 ControllerId = 0);

	// 세션 제거
	bool DestroySession();

	// 세션 접속 주소 획득
	bool GetResolvedConnectString(
		FName SessionName,
		FString& OutConnectString) const;

	// 검색된 세션 목록 반환
	const TArray<FOnlineSessionSearchResult>& GetSearchResults() const;

	// 현재 세션 존재 여부
	bool HasNamedSession() const;

	// 현재 세션 작업 진행 여부
	bool IsBusy() const;

	// 현재 세션 설정 반환
	FOnlineSessionSettings* GetSessionSettings() const;

	// 세션 설정 업데이트 (반영 성공 여부 반환)
	bool UpdateSessionSettings(FOnlineSessionSettings& NewSettings);

public:
	// 세션 작업 완료 이벤트
	FOnCreateSessionComplete OnCreateSessionComplete;
	FOnFindSessionsComplete OnFindSessionsComplete;
	FOnJoinSessionComplete OnJoinSessionComplete;
	FOnDestroySessionComplete OnDestroySessionComplete;
	FOnUpdateSessionComplete OnUpdateSessionComplete;

	// Steam 초대 수락 이벤트
	FOnSessionInviteAccepted OnSessionInviteAccepted;

private:
	// Online Subsystem 및 Session Interface 초기화
	bool InitializeSessionInterface();

	// 세션 작업 시작 및 종료
	bool StartSessionOperation(ESessionOperation Operation);
	void FinishSessionOperation();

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

	// 세션 설정 업데이트 완료
	void HandleUpdateSessionComplete(
		FName SessionName,
		bool bWasSuccessful);

	// 세션 초대 수락
	void HandleSessionUserInviteAccepted(
		const bool bWasSuccessful,
		const int32 ControllerId,
		FUniqueNetIdPtr UserId,
		const FOnlineSessionSearchResult& InviteResult);

private:
	// Online Subsystem 세션 인터페이스
	IOnlineSessionPtr SessionInterface;

	// 세션 검색 결과
	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	// 현재 진행 중인 세션 작업
	ESessionOperation CurrentOperation = ESessionOperation::None;

	// 세션 작업 델리게이트 핸들
	FDelegateHandle CreateSessionDelegateHandle;
	FDelegateHandle FindSessionsDelegateHandle;
	FDelegateHandle JoinSessionDelegateHandle;
	FDelegateHandle DestroySessionDelegateHandle;
	FDelegateHandle UpdateSessionDelegateHandle;

	// 초대 수락 델리게이트 핸들
	FDelegateHandle InviteAcceptedDelegateHandle;
};
