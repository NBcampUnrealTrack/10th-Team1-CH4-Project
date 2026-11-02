// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineSessionSettings.h"

#include "Interfaces/OnlineSessionInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "SessionManager.generated.h"

/* 세션 작업 유형 */
enum class ESessionOperation : uint8
{
	None,   // 진행 중인 작업 없음
	Create, // 세션 생성
	Find,   // 세션 검색
	Join,   // 세션 참가
	Destroy // 세션 종료 및 제거
};

UCLASS()
class NINJAACADEMY_API USessionManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 세션 작업 완료 델리게이트
	FOnCreateSessionComplete OnCreateSessionComplete;
	FOnFindSessionsComplete OnFindSessionsComplete;
	FOnJoinSessionComplete OnJoinSessionComplete;
	FOnDestroySessionComplete OnDestroySessionComplete;

protected:
	// OnlineSubsystem 세션 인터페이스
	IOnlineSessionPtr SessionInterface;

	// 세션 검색 데이터
	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	// 현재 진행 중인 세션 작업
	ESessionOperation CurrentOperation = ESessionOperation::None;

	// OnlineSubsystem 콜백 델리게이트 핸들
	FDelegateHandle CreateSessionCompleteHandle;
	FDelegateHandle FindSessionsCompleteHandle;
	FDelegateHandle JoinSessionCompleteHandle;
	FDelegateHandle DestroySessionCompleteHandle;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

public:
	// 세션 생성
	void CreateSession(
		int32 MaxPlayers,
		bool bIsPrivate = false);

	// 세션 검색
	void FindSessions();

	// 세션 참가
	void JoinSession(
		const FOnlineSessionSearchResult& SearchResult,
		int32 ControllerId = 0);

	// 세션 파괴
	void DestroySession();

	// 검색 결과 반환
	const TArray<FOnlineSessionSearchResult>& GetSearchResults() const;

protected:
	// OnlineSubsystem 초기화
	void InitializeSessionInterface();

	// 세션 작업 시작
	bool StartSessionOperation(ESessionOperation Operation);

	// 세션 작업 종료
	void FinishSessionOperation();

	// 등록된 엔진 델리게이트 해제
	void ClearSessionDelegates();

	// 세션 생성 완료 콜백
	void HandleCreateSessionComplete(
		FName SessionName,
		bool bWasSuccessful);

	// 세션 검색 완료 콜백
	void HandleFindSessionsComplete(bool bWasSuccessful);

	// 세션 참가 완료 콜백
	void HandleJoinSessionComplete(
		FName SessionName,
		EOnJoinSessionCompleteResult::Type Result);

	// 세션 파괴 완료 콜백
	void HandleDestroySessionComplete(
		FName SessionName,
		bool bWasSuccessful);
};
