// Copyright OneBee Studios. All rights reserved.

#include "UI/NAHostMenuWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Data/DataAsset/MapDataAsset.h"
#include "Engine/LocalPlayer.h"
#include "Manager/GameSettingManager.h"
#include "UI/Common/NAButton.h"
#include "UI/NAUIManagerSubsystem.h"

void UNAHostMenuWidget::NativeOnInitialized() // UI 초기화 및 버튼 바인딩 함수
{
	Super::NativeOnInitialized();

	// 공개 / 비공개 중 선택되지 않은 쪽은 비활성화된 것처럼 보이게 한다. (클릭은 가능)
	if (Btn_Public)
	{
		Btn_Public->SetLookDisabledWhenDeselected(true);
		Btn_Public->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandlePublicClicked);
	}

	if (Btn_Private)
	{
		Btn_Private->SetLookDisabledWhenDeselected(true);
		Btn_Private->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandlePrivateClicked);
	}

	if (Btn_PrevMap)
	{
		Btn_PrevMap->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandlePrevMapClicked);
	}

	if (Btn_NextMap)
	{
		Btn_NextMap->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleNextMapClicked);
	}

	if (Btn_IncreaseMaxPlayers)
	{
		Btn_IncreaseMaxPlayers->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleIncreaseMaxPlayersClicked);
	}

	if (Btn_DecreaseMaxPlayers)
	{
		Btn_DecreaseMaxPlayers->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleDecreaseMaxPlayersClicked);
	}

	if (Btn_IncreaseProfessorCount)
	{
		Btn_IncreaseProfessorCount->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleIncreaseProfessorCountClicked);
	}

	if (Btn_DecreaseProfessorCount)
	{
		Btn_DecreaseProfessorCount->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleDecreaseProfessorCountClicked);
	}

	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleBackClicked);
	}

	if (Btn_CreateGame)
	{
		Btn_CreateGame->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandleCreateGameClicked);
	}

	UpdateVisibilityButtons();

	InitializeMapSelection();

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::HandlePublicClicked() // 퍼블릭 버튼 클릭
{
	// 이미 선택된 버튼을 다시 누르면 아무것도 하지 않는다.
	if (bIsPublic)
	{
		return;
	}

	bIsPublic = true;
	UpdateVisibilityButtons();

	UE_LOG(LogTemp, Log, TEXT("Room: Public"));
}

void UNAHostMenuWidget::HandlePrivateClicked() // 프라이베잇 버튼 클릭
{
	if (!bIsPublic)
	{
		return;
	}

	bIsPublic = false;
	UpdateVisibilityButtons();

	UE_LOG(LogTemp, Log, TEXT("Room: Private"));
}

void UNAHostMenuWidget::UpdateVisibilityButtons() // 선택된 버튼만 눌린 상태로 유지하는 함수
{
	if (Btn_Public)
	{
		Btn_Public->SetSelected(bIsPublic);
	}

	if (Btn_Private)
	{
		Btn_Private->SetSelected(!bIsPublic);
	}
}

void UNAHostMenuWidget::HandlePrevMapClicked()
{
	SelectMap(SelectedMapIndex - 1);
}

void UNAHostMenuWidget::HandleNextMapClicked()
{
	SelectMap(SelectedMapIndex + 1);
}

void UNAHostMenuWidget::InitializeMapSelection()
{
	// 미리보기 이미지가 있을 때 되돌릴 WBP에 지정된 Visibility
	if (Img_MapThumbnail)
	{
		MapThumbnailVisibility = Img_MapThumbnail->GetVisibility();
	}

	SelectableMapTypes.Reset();
	SelectedMapIndex = INDEX_NONE;

	const UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>();
	const UMapDataAsset* MapDataAsset = IsValid(NAAdvancedFriendsGameInstance)
		? NAAdvancedFriendsGameInstance->GetMapDataAsset()
		: nullptr;

	if (IsValid(MapDataAsset))
	{
		for (const TPair<EGameMapType, FGameMapData>& GameMap : MapDataAsset->GameMaps)
		{
			// 미선택 키이거나 맵 에셋이 비어 있으면 선택할 수 없다.
			if (GameMap.Key == EGameMapType::None || GameMap.Value.Map.IsNull())
			{
				continue;
			}

			SelectableMapTypes.Add(GameMap.Key);
		}

		// 데이터 에셋에 추가한 순서와 관계없이 enum 순서로 표시
		SelectableMapTypes.Sort();
	}

	if (SelectableMapTypes.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Host Menu] No selectable game map in MapDataAsset."));

		UpdateMapInfo();
		return;
	}

	// 이전에 선택했던 맵이 있으면 유지, 없으면 첫 번째 맵
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	const int32 PreviousIndex = SelectableMapTypes.IndexOfByKey(GameSettingManager->GetGameMapType());

	SelectMap(PreviousIndex != INDEX_NONE ? PreviousIndex : 0);
}

void UNAHostMenuWidget::SelectMap(int32 NewIndex)
{
	const int32 MapCount = SelectableMapTypes.Num();

	if (MapCount == 0)
	{
		return;
	}

	// 첫 번째 맵에서 이전을 누르면 마지막 맵, 마지막 맵에서 다음을 누르면 첫 번째 맵
	SelectedMapIndex = (NewIndex % MapCount + MapCount) % MapCount;

	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetGameMapType(SelectableMapTypes[SelectedMapIndex]);

	UpdateMapInfo();
}

void UNAHostMenuWidget::UpdateMapInfo()
{
	const FGameMapData* MapData = nullptr;

	if (SelectableMapTypes.IsValidIndex(SelectedMapIndex))
	{
		const UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>();
		const UMapDataAsset* MapDataAsset = IsValid(NAAdvancedFriendsGameInstance)
			? NAAdvancedFriendsGameInstance->GetMapDataAsset()
			: nullptr;

		if (IsValid(MapDataAsset))
		{
			MapData = MapDataAsset->GameMaps.Find(SelectableMapTypes[SelectedMapIndex]);
		}
	}

	if (Txt_MapName)
	{
		Txt_MapName->SetText(MapData ? MapData->MapName : FText::GetEmpty());
	}

	if (Txt_MapDescription)
	{
		Txt_MapDescription->SetText(MapData ? MapData->Description : FText::GetEmpty());
	}

	if (Img_MapThumbnail)
	{
		if (MapData && MapData->Thumbnail.IsNull() == false)
		{
			// 미리보기 이미지는 비동기로 로드해서 표시 (크기는 WBP에 지정된 값 유지)
			Img_MapThumbnail->SetBrushFromSoftTexture(MapData->Thumbnail);
			Img_MapThumbnail->SetVisibility(MapThumbnailVisibility);
		}
		else
		{
			// 미리보기 이미지가 없으면 자리만 남기고 숨김
			Img_MapThumbnail->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	// 넘겨볼 다른 맵이 없으면 이전 / 다음 버튼 비활성화
	const bool bCanChangeMap = SelectableMapTypes.Num() > 1;

	if (Btn_PrevMap)
	{
		Btn_PrevMap->SetIsEnabled(bCanChangeMap);
	}

	if (Btn_NextMap)
	{
		Btn_NextMap->SetIsEnabled(bCanChangeMap);
	}
}

void UNAHostMenuWidget::HandleIncreaseMaxPlayersClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetMaxPlayerCount(GameSettingManager->GetMaxPlayerCount() + 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::HandleDecreaseMaxPlayersClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetMaxPlayerCount(GameSettingManager->GetMaxPlayerCount() - 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::UpdatedMaxPlayersTextBlock()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	const int32 MaxPlayerCount = GameSettingManager->GetMaxPlayerCount();

	Txt_MaxPlayers->SetText(FText::AsNumber(MaxPlayerCount));
}

void UNAHostMenuWidget::HandleIncreaseProfessorCountClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetTargetProfessorCount(GameSettingManager->GetTargetProfessorCount() + 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::HandleDecreaseProfessorCountClicked()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	GameSettingManager->SetTargetProfessorCount(GameSettingManager->GetTargetProfessorCount() - 1);

	RefreshPlayerCountSettings();
}

void UNAHostMenuWidget::UpdatedProfessorCountTextBlock()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	const int32 TargetProfessorCount = GameSettingManager->GetTargetProfessorCount();

	Txt_ProfessorCount->SetText(FText::AsNumber(TargetProfessorCount));
}

void UNAHostMenuWidget::RefreshPlayerCountSettings()
{
	UpdatedMaxPlayersTextBlock();
	UpdatedProfessorCountTextBlock();
	UpdatePlayerCountButtons();
}

void UNAHostMenuWidget::UpdatePlayerCountButtons()
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	const int32 MaxPlayerCount = GameSettingManager->GetMaxPlayerCount();
	const int32 TargetProfessorCount = GameSettingManager->GetTargetProfessorCount();

	// 최대 인원 수와 교수 수는 서로의 제약에 영향을 주므로 4개 버튼을 함께 갱신
	if (Btn_IncreaseMaxPlayers)
	{
		Btn_IncreaseMaxPlayers->SetIsEnabled(GameSettingManager->CanSetMaxPlayerCount(MaxPlayerCount + 1));
	}

	if (Btn_DecreaseMaxPlayers)
	{
		Btn_DecreaseMaxPlayers->SetIsEnabled(GameSettingManager->CanSetMaxPlayerCount(MaxPlayerCount - 1));
	}

	if (Btn_IncreaseProfessorCount)
	{
		Btn_IncreaseProfessorCount->SetIsEnabled(GameSettingManager->CanSetTargetProfessorCount(TargetProfessorCount + 1));
	}

	if (Btn_DecreaseProfessorCount)
	{
		Btn_DecreaseProfessorCount->SetIsEnabled(GameSettingManager->CanSetTargetProfessorCount(TargetProfessorCount - 1));
	}
}

// BACK 버튼 클릭
void UNAHostMenuWidget::HandleBackClicked()
{
	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager =
		LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();

	if (IsValid(UIManager))
	{
		UIManager->ShowMainMenu();
	}
}

// 세션 생성 버튼 클릭
void UNAHostMenuWidget::HandleCreateGameClicked()
{
	UE_LOG(LogTemp, Log, TEXT("Create Game Requested: %s"),
		   bIsPublic ? TEXT("Public") : TEXT("Private"));

	if (UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>())
	{
		UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

		const int32 MaxPlayerCount = GameSettingManager->GetMaxPlayerCount();

		NAAdvancedFriendsGameInstance->CreateGameSession(MaxPlayerCount, !bIsPublic);
	}
}
