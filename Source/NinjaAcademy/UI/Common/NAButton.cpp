// Copyright OneBee Studios. All rights reserved.

#include "UI/Common/NAButton.h"

#include "Components/ButtonSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UNAButton::NativePreConstruct()
{
	Super::NativePreConstruct();

	// PreConstruct는 디자이너 미리보기에서도 호출되므로 라벨·아이콘·정렬·색이 에디터에 바로 보인다.
	ApplyLabel();
	ApplyIcon();
	ApplyAlignment();
	ApplyColors();
}

void UNAButton::NativeConstruct()
{
	Super::NativeConstruct();

	if (Button_)
	{
		Button_->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
		Button_->OnPressed.AddUniqueDynamic(this, &ThisClass::HandlePressed);
		Button_->OnReleased.AddUniqueDynamic(this, &ThisClass::HandleReleased);
		Button_->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleHovered);
		Button_->OnUnhovered.AddUniqueDynamic(this, &ThisClass::HandleUnhovered);
	}
}

void UNAButton::NativeDestruct()
{
	if (Button_)
	{
		Button_->OnClicked.RemoveAll(this);
		Button_->OnPressed.RemoveAll(this);
		Button_->OnReleased.RemoveAll(this);
		Button_->OnHovered.RemoveAll(this);
		Button_->OnUnhovered.RemoveAll(this);
	}

	SetPressedVisual(false);

	Super::NativeDestruct();
}

void UNAButton::SetLabelText(const FText& InText)
{
	LabelText = InText;
	ApplyLabel();
}

void UNAButton::SetButtonColor(FLinearColor InColor)
{
	bOverrideButtonColor = true;
	ButtonColor = InColor;
	ApplyColors();
}

void UNAButton::SetLabelColor(FSlateColor InColor)
{
	bOverrideLabelColor = true;
	LabelColor = InColor;
	ApplyColors();
}

void UNAButton::SetIcon(UObject* InIconResource)
{
	IconResource = InIconResource;
	ApplyIcon();
}

void UNAButton::SetContentAlignment(EHorizontalAlignment InAlignment)
{
	ContentAlignment = InAlignment;
	ApplyAlignment();
}

void UNAButton::HandleClicked()
{
	OnClicked.Broadcast();
}

void UNAButton::HandlePressed()
{
	SetPressedVisual(true);
	OnPressed.Broadcast();
}

void UNAButton::HandleReleased()
{
	SetPressedVisual(false);
	OnReleased.Broadcast();
}

void UNAButton::HandleHovered()
{
	OnHovered.Broadcast();
}

void UNAButton::HandleUnhovered()
{
	OnUnhovered.Broadcast();
}

void UNAButton::ApplyLabel()
{
	if (TextBlock_Label)
	{
		TextBlock_Label->SetText(LabelText);
	}
}

void UNAButton::ApplyIcon()
{
	if (!Image_Icon)
	{
		return;
	}

	if (IconResource)
	{
		Image_Icon->SetBrushResourceObject(IconResource);
		Image_Icon->SetDesiredSizeOverride(IconSize);
		Image_Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		// Collapsed는 HorizontalBox 슬롯 Padding까지 함께 사라지므로 텍스트만 남는다.
		Image_Icon->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UNAButton::ApplyAlignment()
{
	// Button_의 자식(HorizontalBox 또는 TextBlock)을 통째로 좌/중/우로 옮긴다.
	if (Button_)
	{
		if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button_->GetContentSlot()))
		{
			ContentSlot->SetHorizontalAlignment(ContentAlignment);
		}
	}

	// 라벨이 여러 줄이 될 때도 같은 방향으로 정렬되게 맞춘다.
	if (TextBlock_Label)
	{
		ETextJustify::Type Justify = ETextJustify::Center;
		if (ContentAlignment == HAlign_Left)
		{
			Justify = ETextJustify::Left;
		}
		else if (ContentAlignment == HAlign_Right)
		{
			Justify = ETextJustify::Right;
		}

		TextBlock_Label->SetJustification(Justify);
	}
}

void UNAButton::ApplyColors()
{
	if (Button_ && bOverrideButtonColor)
	{
		// WBP에서 만든 스타일(Rounded Box, 테두리, 사운드, Disabled)은 그대로 두고 채우기 색만 바꾼다.
		// 매번 절대값으로 덮어쓰므로 여러 번 호출해도 색이 누적되지 않는다.
		FButtonStyle Style = Button_->GetStyle();

		FLinearColor Hovered = FMath::Lerp(ButtonColor, FLinearColor::White, HoveredLighten);
		Hovered.A = ButtonColor.A;

		FLinearColor Pressed = ButtonColor * (1.f - PressedDarken);
		Pressed.A = ButtonColor.A;

		Style.Normal.TintColor = FSlateColor(ButtonColor);
		Style.Hovered.TintColor = FSlateColor(Hovered);
		Style.Pressed.TintColor = FSlateColor(Pressed);

		Button_->SetStyle(Style);
	}

	if (bOverrideLabelColor)
	{
		if (TextBlock_Label)
		{
			TextBlock_Label->SetColorAndOpacity(LabelColor);
		}

		// 시안처럼 아이콘과 글자를 같은 색으로 맞춘다.
		if (Image_Icon)
		{
			Image_Icon->SetColorAndOpacity(LabelColor.GetSpecifiedColor());
		}
	}
}

void UNAButton::SetPressedVisual(bool bPressed)
{
	if (Button_)
	{
		Button_->SetRenderTranslation(FVector2D(0.f, bPressed ? PressedOffsetY : 0.f));
	}
}
