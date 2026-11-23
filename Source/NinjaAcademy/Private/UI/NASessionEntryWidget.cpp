// Copyright OneBee Studios. All rights reserved.

#include "UI/NASessionEntryWidget.h"

#include "Components/TextBlock.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "UI/Common/NAButton.h"
#include "UI/Common/NAProgressBar.h"

// UI 초기화 및 버튼 바인딩
void UNASessionEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Btn_Join)
	{
		Btn_Join->OnClicked.AddDynamic(
			this, &UNASessionEntryWidget::HandleJoinClicked);
	}
}

// 방 정보 표시
void UNASessionEntryWidget::SetRoomInfo(const FRoomInfo& InRoomInfo)
{
	RoomInfo = InRoomInfo;

	if (Txt_HostName)
	{
		Txt_HostName->SetText(FText::FromString(RoomInfo.HostNickname));
	}

	if (Txt_PlayerCount)
	{
		Txt_PlayerCount->SetText(FText::Format(
			PlayerCountFormat,
			FText::AsNumber(RoomInfo.CurrentPlayers),
			FText::AsNumber(RoomInfo.MaxPlayers)));
	}

	if (NAPB_Players)
	{
		const float Percent = RoomInfo.MaxPlayers > 0
			? static_cast<float>(RoomInfo.CurrentPlayers) / static_cast<float>(RoomInfo.MaxPlayers)
			: 0.0f;

		NAPB_Players->SetPercent(Percent);
	}
}

// 방장 닉네임 검색어 일치 여부
bool UNASessionEntryWidget::MatchesHostName(const FString& SearchText) const
{
	if (SearchText.IsEmpty() == true)
	{
		return true;
	}

	return RoomInfo.HostNickname.Contains(SearchText, ESearchCase::IgnoreCase);
}

// 참가 버튼 클릭
void UNASessionEntryWidget::HandleJoinClicked()
{
	// 검색 시점의 세션 검색 결과로 참가 (다른 참가 요청이 진행 중이면 SessionManager가 거절)
	if (UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>())
	{
		NAAdvancedFriendsGameInstance->JoinGameSession(RoomInfo.SearchResult);
	}
}
