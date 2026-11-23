// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAHostMenuWidget.generated.h"

class UImage;
class UNAButton;
class UTextBlock;
enum class EGameMapType : uint8;

UCLASS()
class NINJAACADEMY_API UNAHostMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	/* 공개 여부 설정 */
protected:
	// 공개 / 비공개 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Public;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Private;

	// 현재 공개 여부 (기본값: 공개 → 처음에는 공개 버튼이 눌린 상태로 시작)
	bool bIsPublic = true;

protected:
	// 퍼블릭 / 프라이베잇 버튼 클릭 이벤트
	UFUNCTION()
	void HandlePublicClicked();

	UFUNCTION()
	void HandlePrivateClicked();

	// 선택 상태에 따른 UI 갱신 (둘 중 하나만 선택)
	void UpdateVisibilityButtons();

	/* 맵 선택 */
protected:
	// 선택된 맵의 미리보기 이미지
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_MapThumbnail;

	// 선택된 맵의 이름
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_MapName;

	// 선택된 맵의 설명
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_MapDescription;

	// 이전 / 다음 맵 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_PrevMap;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_NextMap;

	// 선택 가능한 맵 목록 (MapDataAsset의 GameMaps 중 맵 에셋이 지정된 것, enum 순서)
	TArray<EGameMapType> SelectableMapTypes;

	// SelectableMapTypes에서 현재 선택된 맵의 인덱스
	int32 SelectedMapIndex = INDEX_NONE;

	// WBP에 지정된 미리보기 이미지 Visibility (미리보기 이미지가 없는 맵에서 숨겼다가 되돌릴 때 사용)
	ESlateVisibility MapThumbnailVisibility = ESlateVisibility::SelfHitTestInvisible;

protected:
	UFUNCTION()
	void HandlePrevMapClicked();

	UFUNCTION()
	void HandleNextMapClicked();

	// MapDataAsset에서 선택 가능한 맵 목록을 만들고, 이전에 선택한 맵(없으면 첫 번째 맵)을 선택
	void InitializeMapSelection();

	// 맵 선택 후 GameSettingManager에 반영하고 UI 갱신 (목록 끝에서 반대편으로 순환)
	void SelectMap(int32 NewIndex);

	// 선택된 맵의 이름 / 설명 / 미리보기 이미지와 이전 / 다음 버튼 상태 갱신
	void UpdateMapInfo();

	/* 최대 인원 수 설정 */
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_IncreaseMaxPlayers;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_DecreaseMaxPlayers;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_MaxPlayers;

protected:
	UFUNCTION()
	void HandleIncreaseMaxPlayersClicked();

	UFUNCTION()
	void HandleDecreaseMaxPlayersClicked();

	void UpdatedMaxPlayersTextBlock();

	/* 교수 수 설정 */
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_IncreaseProfessorCount;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_DecreaseProfessorCount;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_ProfessorCount;

protected:
	UFUNCTION()
	void HandleIncreaseProfessorCountClicked();

	UFUNCTION()
	void HandleDecreaseProfessorCountClicked();

	void UpdatedProfessorCountTextBlock();

	/* 인원 수 설정 공통 */
protected:
	// 최대 인원 수 / 교수 수 텍스트와 버튼 활성화 상태를 모두 갱신
	void RefreshPlayerCountSettings();

	// 제약을 어기게 되는 증감 버튼은 비활성화
	void UpdatePlayerCountButtons();

	/* 뒤로가기 */
protected:
	// 뒤로 가기 버튼 클릭 이벤트

	// 뒤로 가기 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Back;

protected:
	UFUNCTION()
	void HandleBackClicked();

	/* 게임 생성 */
protected:
	// 세션 생성 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_CreateGame;

protected:
	// 세션 생성 버튼 클릭 이벤트
	UFUNCTION()
	void HandleCreateGameClicked();
};
