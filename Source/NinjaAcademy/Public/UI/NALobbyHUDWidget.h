// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NALobbyHUDWidget.generated.h"

class AGameStateBase;
class UTextBlock;
class UProgressBar;

UCLASS()
class NINJAACADEMY_API UNALobbyHUDWidget : public UUserWidget
{
	GENERATED_BODY()

	/* UUserWidget Interfaces */
protected:
	// 인원 변경 이벤트 구독 및 초기 표시
	virtual void NativeConstruct() override;

	// 이벤트 구독 해제
	virtual void NativeDestruct() override;

	/* Event Handlers */
protected:
	// GameState 설정 시 준비 인원 갱신
	void HandleGameStateSet(AGameStateBase* GameState);

	// 현재 인원 수 변경 핸들러
	void HandleCurrentPlayerCountUpdated(int32 PlayerCount);

	// 최대 인원 수 변경 이벤트 핸들러
	void HandleMaxPlayerCountUpdated(int32 MaxPlayerCount);

	// 준비 인원 수 변경 이벤트 핸들러
	void HandleReadyPlayerCountUpdated(int32 ReadyPlayerCount);

	// 방 코드 변경 이벤트 핸들러
	// TODO

	// 카운트다운 종료 서버 시각 변경 이벤트 핸들러
	void HandleLobbyCountdownEndServerTimeUpdated(double NewLobbyCountdownEndServerTime);

	/* Helpers */
protected:
	// GameState의 GetServerWorldTimeSeconds() 값을 반환 (실패 시 0 반환)
	double GetServerWorldTimeSeconds() const;

	// 카운트다운 타이머 활성화
	void ActivateCountdown();

	// 카운트다운 타이머 비활성화
	void DeactivateCountdown();

	// 표시용 카운트다운 텍스트
	FText ToDisplayCountdownText(float RemainingTime) const;

	// 준비 비율 프로그래스 바 새로고침
	void RefreshReadyProgressBar();

protected:
	// 카운트다운 업데이트
	void UpdateCountdown();

	/* Members */
protected:
	// 현재 접속 인원
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_CurrentPlayerCount;

	// 최대 인원
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_MaxPlayerCount;

	// 방 코드
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_RoomCode;

	// 준비한 인원
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_ReadyPlayerCount;

	// 준비 대상 전체
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_ReadyTotalCount;

	// 준비 인원 비율
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> PB_ReadyPercentage;

	// 준비 완료 시 나타나는 카운트다운 위젯
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Widget_CountdownPanel;

	// 카운트다운
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Countdown;

protected:
	UPROPERTY(EditAnywhere, Category = "Ready")
	FLinearColor ReadyFillColor = FLinearColor(FColor::FromHex(TEXT("FFCB3D")));

	UPROPERTY(EditAnywhere, Category = "Ready")
	FLinearColor AllReadyFillColor = FLinearColor(FColor::FromHex(TEXT("7BD84E")));

protected:
	// 현재 플레이어 수
	int32 _TotalPlayerCount = 1;

	// 준비 플레이어 수
	int32 _ReadyPlayerCount = 0;

protected:
	// 카운트다운 종료 서버 시각
	double CountdownEndServerTime = 0.0;

	// 카운트다운 타이머 핸들
	FTimerHandle CountdownTimerHandle;

	// 카운트다운 업데이트 간격
	float CountdownUpdateInterval = 0.1f;
};
