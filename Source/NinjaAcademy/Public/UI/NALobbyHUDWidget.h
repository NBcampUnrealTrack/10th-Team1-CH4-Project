// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NALobbyHUDWidget.generated.h"

class AGameStateBase;
class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNALobbyHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	// 인원 변경 이벤트 구독 및 초기 표시
	virtual void NativeConstruct() override;

	// 이벤트 구독 해제
	virtual void NativeDestruct() override;

private:
	// GameState 설정 시 준비 인원 갱신
	void HandleGameStateSet(AGameStateBase* GameState);

	// 준비·접속 인원 변경 처리
	void HandlePlayerCountUpdated(int32 PlayerCount);

	// 준비 인원과 접속 인원 표시
	void RefreshReadyCount();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_ReadyCount;
};
