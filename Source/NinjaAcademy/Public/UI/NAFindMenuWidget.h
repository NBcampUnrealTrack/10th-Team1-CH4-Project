// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAFindMenuWidget.generated.h"

class UEditableTextBox;
class UNAButton;
class UNASessionEntryWidget;
class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UWidget;
class UWidgetSwitcher;
struct FRoomInfo;

UCLASS()
class NINJAACADEMY_API UNAFindMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// 방 목록 검색 요청 (검색 중 상태로 전환)
	void RequestRoomList();

	// 방 목록 줄을 다시 만들고 목록 상태 갱신
	void RebuildRoomList(const TArray<FRoomInfo>& RoomList);

	// 검색 중 상태 전환 (검색 중에는 새로고침 버튼 비활성화)
	void SetSearching(bool bIsSearching);

	// 방장 이름 검색어로 줄을 보이거나 숨기고, 방 개수와 목록 상태 갱신
	void ApplySearchFilter();

protected:
	// 방 목록 갱신 완료 (검색 실패 시 빈 목록)
	void HandleRoomListUpdated(bool bWasSuccessful);

	// 방장 이름 검색어 입력 변경 이벤트 핸들러 (입력할 때마다 바로 적용)
	UFUNCTION()
	void HandleSearchTextChanged(const FText& Text);

	// 검색어 지우기 버튼 클릭 이벤트 핸들러
	UFUNCTION()
	void HandleClearSearchClicked();

	// 새로고침 버튼 클릭 이벤트 핸들러
	UFUNCTION()
	void HandleRefreshClicked();

	// 뒤로 가기 버튼 클릭 이벤트 핸들러
	UFUNCTION()
	void HandleBackClicked();

protected:
	// 방장 이름 검색어 (앞뒤 공백 제거, 새로고침 후에도 유지)
	FString SearchText;

	// 방 목록 검색 진행 여부 (검색 중에는 목록 상태를 바꾸지 않음)
	bool bIsRoomListSearching = false;

	/* Widgets */
protected:
	// 뒤로 가기 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Back;

	// 새로고침 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Refresh;

	// 방 개수 (없으면 표시하지 않음)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_RoomCount;

	// 방장 이름 검색 입력창
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> ETB_Search;

	// 목록 상태 전환 (SB_Rooms, VB_Searching, VB_Empty, VB_NoMatch가 직접 자식이어야 함)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WS_ListState;

	// 방 목록 스크롤
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> SB_Rooms;

	// 방 목록 줄을 담는 상자
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_RoomList;

	// 검색 중 표시
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> VB_Searching;

	// 방이 없을 때 표시
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> VB_Empty;

	// 방이 없을 때 표시하는 새로고침 버튼 (없으면 상단 새로고침만 사용)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAButton> Btn_EmptyRefresh;

	// 방은 있지만 검색어에 맞는 방이 없을 때 표시
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> VB_NoMatch;

	// 검색어에 맞는 방이 없을 때 표시하는 검색어 지우기 버튼 (없으면 입력창에서 직접 지움)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAButton> Btn_ClearSearch;

	/* Settings */
protected:
	// 방 목록 한 줄 위젯 클래스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UNASessionEntryWidget> SessionEntryClass;

	// 돌아갈 메인 메뉴 위젯 클래스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> MainMenuClass;

	// 방 개수 문구 ({0}: 방 개수)
	UPROPERTY(EditAnywhere, Category = "FindMenu|Text")
	FText RoomCountFormat = NSLOCTEXT("NAFindMenu", "RoomCount", "방 {0}개");

	// 검색 중 방 개수 문구 ({0}: 검색어에 맞는 방 개수, {1}: 전체 방 개수)
	UPROPERTY(EditAnywhere, Category = "FindMenu|Text")
	FText FilteredRoomCountFormat = NSLOCTEXT("NAFindMenu", "FilteredRoomCount", "방 {0}/{1}개");
};
