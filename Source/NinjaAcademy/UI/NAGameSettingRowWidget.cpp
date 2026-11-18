// Copyright OneBee Studios. All rights reserved.

#include "UI/NAGameSettingRowWidget.h"

#include "Components/TextBlock.h"
#include "UI/Common/NAButton.h"

void UNAGameSettingRowWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 에디터 디자이너에서도 이름이 보이게 PreConstruct에서 설정
	if (LabelText)
	{
		LabelText->SetText(UEnum::GetDisplayValueAsText(SettingType));
	}
}

void UNAGameSettingRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UpButton->OnClicked.AddDynamic(this, &ThisClass::HandleUpClicked);
	DownButton->OnClicked.AddDynamic(this, &ThisClass::HandleDownClicked);
}

void UNAGameSettingRowWidget::SetValue(float Value)
{
	ValueText->SetText(FText::AsNumber(Value));
}

void UNAGameSettingRowWidget::SetEditable(bool bEditable)
{
	// Hidden: 자리는 남겨서 클라이언트 화면에서도 값 위치가 안 흔들리게
	const ESlateVisibility ButtonVisibility = bEditable ? ESlateVisibility::Visible : ESlateVisibility::Hidden;
	UpButton->SetVisibility(ButtonVisibility);
	DownButton->SetVisibility(ButtonVisibility);
}

void UNAGameSettingRowWidget::HandleUpClicked()
{
	OnChangeRequested.ExecuteIfBound(SettingType, Step);
}

void UNAGameSettingRowWidget::HandleDownClicked()
{
	OnChangeRequested.ExecuteIfBound(SettingType, -Step);
}
