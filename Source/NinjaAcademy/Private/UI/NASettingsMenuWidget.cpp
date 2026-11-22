// Copyright OneBee Studios. All rights reserved.

#include "UI/NASettingsMenuWidget.h"

#include "InputCoreTypes.h"

#include "Components/EditableTextBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "Manager/UserSettingsManager.h"
#include "UI/Common/NAButton.h"
#include "UI/NAUIManagerSubsystem.h"

UNASettingsMenuWidget::UNASettingsMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GraphicsQualityLabels.Add(EGraphicsQuality::Low, NSLOCTEXT("NASettings", "QualityLow", "낮음"));
	GraphicsQualityLabels.Add(EGraphicsQuality::Medium, NSLOCTEXT("NASettings", "QualityMedium", "중간"));
	GraphicsQualityLabels.Add(EGraphicsQuality::High, NSLOCTEXT("NASettings", "QualityHigh", "높음"));
	GraphicsQualityLabels.Add(EGraphicsQuality::Epic, NSLOCTEXT("NASettings", "QualityEpic", "최상"));
}

void UNASettingsMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true);

	Slider_MasterVolume->OnValueChanged.AddDynamic(this, &ThisClass::HandleMasterVolumeChanged);
	Slider_MouseSensitivity->OnValueChanged.AddDynamic(this, &ThisClass::HandleMouseSensitivityChanged);
	ETB_MasterVolume->OnTextCommitted.AddDynamic(this, &ThisClass::HandleMasterVolumeTextCommitted);
	ETB_MouseSensitivity->OnTextCommitted.AddDynamic(this, &ThisClass::HandleMouseSensitivityTextCommitted);
	NABtn_GraphicsQualityPrev->OnClicked.AddDynamic(this, &ThisClass::HandleGraphicsQualityPrevClicked);
	NABtn_GraphicsQualityNext->OnClicked.AddDynamic(this, &ThisClass::HandleGraphicsQualityNextClicked);
	NABtn_Close->OnClicked.AddDynamic(this, &ThisClass::HandleCloseClicked);

	// 볼륨은 0 ~ 1, 감도 범위는 시스템 데이터에서 가져온다 (StepSize는 WBP에서 지정)
	Slider_MasterVolume->SetMinValue(0.f);
	Slider_MasterVolume->SetMaxValue(1.f);

	if (const UUserSettingsManager* UserSettingsManager = GetUserSettingsManager())
	{
		Slider_MouseSensitivity->SetMinValue(UserSettingsManager->GetMinMouseSensitivity());
		Slider_MouseSensitivity->SetMaxValue(UserSettingsManager->GetMaxMouseSensitivity());
	}
}

void UNASettingsMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshAll();
}

void UNASettingsMenuWidget::NativeDestruct()
{
	// 닫기 버튼 말고 다른 경로로 사라져도(레벨 이동 등) 바뀐 값은 저장
	if (UUserSettingsManager* UserSettingsManager = GetUserSettingsManager())
	{
		UserSettingsManager->SaveSettings();
	}

	Super::NativeDestruct();
}

FReply UNASettingsMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (!InKeyEvent.IsRepeat())
		{
			HandleCloseClicked();
		}
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UNASettingsMenuWidget::HandleMasterVolumeChanged(float NewValue)
{
	UUserSettingsManager* UserSettingsManager = GetUserSettingsManager();
	if (!IsValid(UserSettingsManager))
	{
		return;
	}

	UserSettingsManager->SetMasterVolume(NewValue);
	RefreshMasterVolumeText(UserSettingsManager->GetMasterVolume());
}

void UNASettingsMenuWidget::HandleMouseSensitivityChanged(float NewValue)
{
	UUserSettingsManager* UserSettingsManager = GetUserSettingsManager();
	if (!IsValid(UserSettingsManager))
	{
		return;
	}

	// 입력칸에 보이는 자릿수와 저장 값이 어긋나지 않게 반올림해서 저장
	UserSettingsManager->SetMouseSensitivity(RoundMouseSensitivity(NewValue));
	RefreshMouseSensitivityText(UserSettingsManager->GetMouseSensitivity());
}

void UNASettingsMenuWidget::HandleMasterVolumeTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	UUserSettingsManager* UserSettingsManager = GetUserSettingsManager();
	if (!IsValid(UserSettingsManager))
	{
		return;
	}

	float TypedValue = 0.f;
	if (CommitMethod != ETextCommit::OnCleared && TryParseNumber(Text, TypedValue))
	{
		// 0 ~ 100 정수로 받아서 0 ~ 1 볼륨으로 저장
		const int32 Percent = FMath::Clamp(FMath::RoundToInt(TypedValue), 0, 100);
		UserSettingsManager->SetMasterVolume(Percent / 100.f);
	}

	// 적용된 값(또는 잘못된 입력이면 원래 값)으로 슬라이더와 입력칸을 맞춘다
	Slider_MasterVolume->SetValue(UserSettingsManager->GetMasterVolume());
	RefreshMasterVolumeText(UserSettingsManager->GetMasterVolume());
}

void UNASettingsMenuWidget::HandleMouseSensitivityTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	UUserSettingsManager* UserSettingsManager = GetUserSettingsManager();
	if (!IsValid(UserSettingsManager))
	{
		return;
	}

	float TypedValue = 0.f;
	if (CommitMethod != ETextCommit::OnCleared && TryParseNumber(Text, TypedValue))
	{
		// 범위는 SetMouseSensitivity가 맞춘다
		UserSettingsManager->SetMouseSensitivity(RoundMouseSensitivity(TypedValue));
	}

	Slider_MouseSensitivity->SetValue(UserSettingsManager->GetMouseSensitivity());
	RefreshMouseSensitivityText(UserSettingsManager->GetMouseSensitivity());
}

void UNASettingsMenuWidget::HandleGraphicsQualityPrevClicked()
{
	StepGraphicsQuality(-1);
}

void UNASettingsMenuWidget::HandleGraphicsQualityNextClicked()
{
	StepGraphicsQuality(1);
}

void UNASettingsMenuWidget::HandleCloseClicked()
{
	if (UUserSettingsManager* UserSettingsManager = GetUserSettingsManager())
	{
		UserSettingsManager->SaveSettings();
	}

	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>())
		{
			UIManager->CloseSettingsMenu();
		}
	}
}

void UNASettingsMenuWidget::RefreshAll()
{
	const UUserSettingsManager* UserSettingsManager = GetUserSettingsManager();
	if (!IsValid(UserSettingsManager))
	{
		return;
	}

	// SetValue는 OnValueChanged를 부르지 않으므로 텍스트는 직접 갱신
	Slider_MasterVolume->SetValue(UserSettingsManager->GetMasterVolume());
	RefreshMasterVolumeText(UserSettingsManager->GetMasterVolume());

	Slider_MouseSensitivity->SetValue(UserSettingsManager->GetMouseSensitivity());
	RefreshMouseSensitivityText(UserSettingsManager->GetMouseSensitivity());

	RefreshGraphicsQuality(UserSettingsManager->GetGraphicsQuality());
}

void UNASettingsMenuWidget::RefreshMasterVolumeText(float MasterVolume)
{
	const int32 Percent = FMath::RoundToInt(MasterVolume * 100.f);
	ETB_MasterVolume->SetText(FText::Format(MasterVolumeFormat, FText::AsNumber(Percent)));
}

void UNASettingsMenuWidget::RefreshMouseSensitivityText(float MouseSensitivity)
{
	FNumberFormattingOptions Options;
	Options.UseGrouping = false;
	Options.MinimumFractionalDigits = MouseSensitivityFractionDigits;
	Options.MaximumFractionalDigits = MouseSensitivityFractionDigits;

	ETB_MouseSensitivity->SetText(FText::Format(MouseSensitivityFormat, FText::AsNumber(MouseSensitivity, &Options)));
}

void UNASettingsMenuWidget::RefreshGraphicsQuality(EGraphicsQuality GraphicsQuality)
{
	if (const FText* Label = GraphicsQualityLabels.Find(GraphicsQuality))
	{
		Txt_GraphicsQualityValue->SetText(*Label);
	}
	else
	{
		// 표시 이름을 지정하지 않은 단계는 enum 이름으로 표시
		Txt_GraphicsQualityValue->SetText(UEnum::GetDisplayValueAsText(GraphicsQuality));
	}

	// 양 끝 단계에서는 더 갈 수 없는 쪽 버튼을 비활성화
	const int32 Index = static_cast<int32>(GraphicsQuality);
	const int32 LastIndex = static_cast<int32>(EGraphicsQuality::Count) - 1;

	NABtn_GraphicsQualityPrev->SetIsEnabled(Index > 0);
	NABtn_GraphicsQualityNext->SetIsEnabled(Index < LastIndex);
}

void UNASettingsMenuWidget::StepGraphicsQuality(int32 Direction)
{
	UUserSettingsManager* UserSettingsManager = GetUserSettingsManager();
	if (!IsValid(UserSettingsManager))
	{
		return;
	}

	const int32 LastIndex = static_cast<int32>(EGraphicsQuality::Count) - 1;
	const int32 NewIndex = FMath::Clamp(static_cast<int32>(UserSettingsManager->GetGraphicsQuality()) + Direction, 0, LastIndex);

	UserSettingsManager->SetGraphicsQuality(static_cast<EGraphicsQuality>(NewIndex));
	RefreshGraphicsQuality(UserSettingsManager->GetGraphicsQuality());
}

bool UNASettingsMenuWidget::TryParseNumber(const FText& Text, float& OutValue)
{
	// 숫자와 소수점만 남긴다 ("80%", " 1.5 " 같은 입력 허용)
	FString NumberString;
	for (const TCHAR Character : Text.ToString())
	{
		if (FChar::IsDigit(Character) || Character == TEXT('.'))
		{
			NumberString.AppendChar(Character);
		}
	}

	return !NumberString.IsEmpty() && LexTryParseString(OutValue, *NumberString);
}

float UNASettingsMenuWidget::RoundMouseSensitivity(float MouseSensitivity) const
{
	const float Unit = FMath::Pow(10.f, -static_cast<float>(MouseSensitivityFractionDigits));
	return FMath::GridSnap(MouseSensitivity, Unit);
}

UUserSettingsManager* UNASettingsMenuWidget::GetUserSettingsManager() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UUserSettingsManager>() : nullptr;
}
