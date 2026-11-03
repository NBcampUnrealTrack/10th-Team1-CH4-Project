// Copyright OneBee Studios. All rights reserved.


#include "UI/NAHostMenuWidget.h"
#include "Components/Button.h"


void UNAHostMenuWidget::NativeOnInitialized() // UI 초기화 및 버튼 바인딩 함수 
{
	Super::NativeOnInitialized();

	if (Btn_Public) 
	{
		Btn_Public->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandlePublicClicked);
	}

	if (Btn_Private)
	{
		Btn_Private->OnClicked.AddDynamic(
			this, &UNAHostMenuWidget::HandlePrivateClicked);
	}

	UpdateVisibilityButtons();
}

void UNAHostMenuWidget::HandlePublicClicked() // 퍼블릭 버튼 클릭
{
	bIsPublic = true;
	UpdateVisibilityButtons();

	UE_LOG(LogTemp, Log, TEXT("Room: Public"));
}

void UNAHostMenuWidget::HandlePrivateClicked() // 프라이베잇 버튼 클릭
{
	bIsPublic = false;
	UpdateVisibilityButtons();

	UE_LOG(LogTemp, Log, TEXT("Room: Private"));
}


void UNAHostMenuWidget::UpdateVisibilityButtons() // 토글이 활성화되면 버튼 색이 바뀌는 함수
{

	if (Btn_Public)
	{
		Btn_Public->SetBackgroundColor(
			bIsPublic ? SelectedColor : UnselectedColor);
	}

	if (Btn_Private)
	{
		Btn_Private->SetBackgroundColor(
			bIsPublic ? UnselectedColor : SelectedColor);
	}
}
