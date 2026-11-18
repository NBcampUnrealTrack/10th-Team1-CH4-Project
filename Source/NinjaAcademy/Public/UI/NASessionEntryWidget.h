// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Data/Struct/RoomInfo.h"

#include "NASessionEntryWidget.generated.h"

class UNAButton;
class UNAProgressBar;
class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNASessionEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 표시할 방 정보 설정
	void SetRoomInfo(const FRoomInfo& InRoomInfo);

	// 방장 닉네임에 검색어가 들어 있는지 (대소문자 무시, 검색어가 비어 있으면 true)
	bool MatchesHostName(const FString& SearchText) const;

protected:
	virtual void NativeOnInitialized() override;

private:
	// 참가 버튼 클릭 이벤트
	UFUNCTION()
	void HandleJoinClicked();

	// 이 줄이 표시하는 방 정보 (참가 시 SearchResult 사용)
	FRoomInfo RoomInfo;

	/* Widgets */
private:
	// 방장 닉네임
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_HostName;

	// 인원 막대 (없으면 인원 숫자만 표시)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAProgressBar> NAPB_Players;

	// 인원 숫자
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_PlayerCount;

	// 참가 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Join;

	/* Settings - Text */
protected:
	// 인원 문구 ({0}: 현재 인원, {1}: 최대 인원)
	UPROPERTY(EditAnywhere, Category = "SessionEntry|Text")
	FText PlayerCountFormat = NSLOCTEXT("NASessionEntry", "PlayerCount", "{0}/{1}");
};
