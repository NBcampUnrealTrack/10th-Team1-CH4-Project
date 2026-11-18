// Copyright OneBee Studios. All rights reserved.

#include "UI/NAFindMenuWidget.h"

#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WidgetSwitcher.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Data/Struct/RoomInfo.h"
#include "Engine/LocalPlayer.h"
#include "UI/Common/NAButton.h"
#include "UI/NASessionEntryWidget.h"
#include "UI/NAUIManagerSubsystem.h"

void UNAFindMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddDynamic(
			this, &UNAFindMenuWidget::HandleBackClicked);
	}

	if (Btn_Refresh)
	{
		Btn_Refresh->OnClicked.AddDynamic(
			this, &UNAFindMenuWidget::HandleRefreshClicked);
	}

	if (Btn_EmptyRefresh)
	{
		Btn_EmptyRefresh->OnClicked.AddDynamic(
			this, &UNAFindMenuWidget::HandleRefreshClicked);
	}

	if (ETB_Search)
	{
		ETB_Search->OnTextChanged.AddDynamic(
			this, &UNAFindMenuWidget::HandleSearchTextChanged);
	}

	if (Btn_ClearSearch)
	{
		Btn_ClearSearch->OnClicked.AddDynamic(
			this, &UNAFindMenuWidget::HandleClearSearchClicked);
	}
}

void UNAFindMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>())
	{
		NAAdvancedFriendsGameInstance->OnRoomListUpdated.AddUObject(
			this, &UNAFindMenuWidget::HandleRoomListUpdated);
	}

	RequestRoomList();
}

void UNAFindMenuWidget::NativeDestruct()
{
	if (UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>())
	{
		NAAdvancedFriendsGameInstance->OnRoomListUpdated.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UNAFindMenuWidget::RequestRoomList()
{
	UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>();

	if (IsValid(NAAdvancedFriendsGameInstance) == false)
	{
		return;
	}

	// 검색 중 상태로 전환
	SetSearching(true);

	// 검색 요청
	NAAdvancedFriendsGameInstance->FindGameSessions();
}

void UNAFindMenuWidget::RebuildRoomList(const TArray<FRoomInfo>& RoomList)
{
	if (VB_RoomList)
	{
		VB_RoomList->ClearChildren();

		if (SessionEntryClass)
		{
			for (const FRoomInfo& RoomInfo : RoomList)
			{
				if (UNASessionEntryWidget* SessionEntry = CreateWidget<UNASessionEntryWidget>(this, SessionEntryClass))
				{
					SessionEntry->SetRoomInfo(RoomInfo);
					VB_RoomList->AddChildToVerticalBox(SessionEntry);
				}
			}
		}
	}

	// 입력해 둔 검색어를 새 목록에 다시 적용
	ApplySearchFilter();
}

void UNAFindMenuWidget::ApplySearchFilter()
{
	if (bIsRoomListSearching == true)
	{
		return;
	}

	int32 TotalCount = 0;
	int32 MatchCount = 0;

	if (VB_RoomList)
	{
		for (UWidget* Child : VB_RoomList->GetAllChildren())
		{
			UNASessionEntryWidget* SessionEntry = Cast<UNASessionEntryWidget>(Child);

			if (IsValid(SessionEntry) == false)
			{
				continue;
			}

			++TotalCount;

			const bool bMatches = SessionEntry->MatchesHostName(SearchText);

			if (bMatches == true)
			{
				++MatchCount;
			}

			SessionEntry->SetVisibility(bMatches
											? ESlateVisibility::SelfHitTestInvisible
											: ESlateVisibility::Collapsed);
		}
	}

	if (Txt_RoomCount)
	{
		Txt_RoomCount->SetText(SearchText.IsEmpty()
								   ? FText::Format(RoomCountFormat, FText::AsNumber(TotalCount))
								   : FText::Format(FilteredRoomCountFormat, FText::AsNumber(MatchCount), FText::AsNumber(TotalCount)));
	}

	if (SB_Rooms)
	{
		SB_Rooms->ScrollToStart();
	}

	if (WS_ListState)
	{
		UWidget* ActiveWidget = SB_Rooms;

		if (TotalCount == 0)
		{
			ActiveWidget = VB_Empty;
		}
		else if (MatchCount == 0)
		{
			ActiveWidget = VB_NoMatch;
		}

		WS_ListState->SetActiveWidget(ActiveWidget);
	}
}

void UNAFindMenuWidget::HandleRoomListUpdated(bool bWasSuccessful)
{
	SetSearching(false);

	// 검색에 실패하면 게임 인스턴스가 목록을 비우므로 방이 없는 상태로 표시
	if (const UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>())
	{
		RebuildRoomList(NAAdvancedFriendsGameInstance->GetRoomList());
	}
}

void UNAFindMenuWidget::HandleSearchTextChanged(const FText& Text)
{
	SearchText = Text.ToString().TrimStartAndEnd();

	ApplySearchFilter();
}

void UNAFindMenuWidget::HandleClearSearchClicked()
{
	if (ETB_Search)
	{
		ETB_Search->SetText(FText::GetEmpty());
	}

	// SetText가 입력 변경 이벤트를 보내지 않는 경우에도 바로 적용되도록 직접 갱신
	SearchText.Reset();

	ApplySearchFilter();
}

void UNAFindMenuWidget::SetSearching(bool bIsSearching)
{
	bIsRoomListSearching = bIsSearching;

	if (Btn_Refresh)
	{
		Btn_Refresh->SetIsEnabled(bIsSearching == false);
	}

	if (Btn_EmptyRefresh)
	{
		Btn_EmptyRefresh->SetIsEnabled(bIsSearching == false);
	}

	if (bIsSearching == true && WS_ListState)
	{
		WS_ListState->SetActiveWidget(VB_Searching);
	}
}

void UNAFindMenuWidget::HandleRefreshClicked()
{
	RequestRoomList();
}

void UNAFindMenuWidget::HandleBackClicked()
{
	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();

	if (IsValid(LocalPlayer) == false)
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();

	if (IsValid(UIManager) == true &&
		MainMenuClass)
	{
		UIManager->ShowScreen(MainMenuClass);
	}
}
