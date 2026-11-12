// Copyright OneBee Studios. All rights reserved.

#include "UI/Common/NAButton.h"

#include "Components/ButtonSlot.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"

namespace NAButtonPrivate
{
static void ApplyCornerRadius(FSlateBrush& Brush, float Radius)
{
	Brush.OutlineSettings.CornerRadii = FVector4(Radius, Radius, Radius, Radius);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
}
} // namespace NAButtonPrivate

void UNAButton::NativePreConstruct()
{
	Super::NativePreConstruct();

	// PreConstruct는 디자이너 미리보기에서도 호출되므로 모든 설정이 에디터에 바로 보인다.
	ApplyLabel();
	ApplyIcon();
	ApplySpacing();
	ApplyAlignment();
	ApplyButtonStyle();
	ApplyShadow();
	ApplyContentColor();

	// 바깥 위젯의 NativeOnInitialized에서 SetSelected를 먼저 불렀더라도 여기서 다시 반영된다.
	UpdatePressOffset();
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

	bIsPressing = false;
	UpdatePressOffset();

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
	ApplyButtonStyle();
}

void UNAButton::SetLabelColor(FSlateColor InColor)
{
	bOverrideLabelColor = true;
	LabelColor = InColor;
	ApplyContentColor();
}

void UNAButton::SetIcon(UObject* InIconResource)
{
	IconResource = InIconResource;
	ApplyIcon();
	ApplySpacing(); // 아이콘 유무에 따라 텍스트 왼쪽 간격이 바뀐다.
}

void UNAButton::SetContentAlignment(EHorizontalAlignment InAlignment)
{
	ContentAlignment = InAlignment;
	ApplyAlignment();
}

void UNAButton::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	ApplyButtonStyle();
	UpdatePressOffset();
}

void UNAButton::SetLookDisabledWhenDeselected(bool bInLookDisabled)
{
	bLookDisabledWhenDeselected = bInLookDisabled;
	ApplyButtonStyle();
}

void UNAButton::HandleClicked()
{
	OnClicked.Broadcast();
}

void UNAButton::HandlePressed()
{
	bIsPressing = true;
	UpdatePressOffset();
	OnPressed.Broadcast();
}

void UNAButton::HandleReleased()
{
	bIsPressing = false;
	UpdatePressOffset();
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

bool UNAButton::HasLabel() const
{
	return TextBlock_Label != nullptr && !LabelText.IsEmpty();
}

void UNAButton::ApplyLabel()
{
	if (!TextBlock_Label)
	{
		return;
	}

	TextBlock_Label->SetText(LabelText);

	// 빈 라벨은 접어서 아이콘 전용 버튼에서 아이콘이 정확히 가운데 오게 한다.
	TextBlock_Label->SetVisibility(HasLabel() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	if (bOverrideLabelFont)
	{
		TextBlock_Label->SetFont(LabelFont);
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
		Image_Icon->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool UNAButton::HasIcon() const
{
	return Image_Icon != nullptr && IconResource != nullptr;
}

void UNAButton::ApplySpacing()
{
	if (!TextBlock_Label)
	{
		return;
	}

	// 아이콘-텍스트 간격은 텍스트의 왼쪽 여백으로 준다.
	// 아이콘이 없으면 0으로 둬서 텍스트만 있는 버튼에서 글자가 한쪽으로 치우치지 않게 한다.
	// (라벨이 비어 있으면 TextBlock_Label이 Collapsed라 이 여백도 함께 사라진다.)
	if (UHorizontalBoxSlot* LabelSlot = Cast<UHorizontalBoxSlot>(TextBlock_Label->Slot))
	{
		LabelSlot->SetPadding(FMargin(HasIcon() ? IconSpacing : 0.f, 0.f, 0.f, 0.f));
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

void UNAButton::ApplyButtonStyle()
{
	if (!Button_)
	{
		return;
	}

	// WBP에서 만든 원본 스타일을 처음 한 번 저장해 두고, 매번 원본에서 다시 계산한다.
	// (선택 상태에서 Normal/Hovered를 덮어써도 선택이 풀리면 원래대로 돌아갈 수 있다.)
	if (!bHasBaseStyle)
	{
		BaseStyle = Button_->GetStyle();
		BaseContentColor = Button_->GetColorAndOpacity();
		bHasBaseStyle = true;
	}

	// 테두리 색·두께, 사운드, Padding은 원본 그대로 두고 모서리와 채우기 색만 덮어쓴다.
	FButtonStyle Style = BaseStyle;

	// 모든 상태의 모서리를 같은 값으로 맞춘다.
	for (FSlateBrush* Brush : {&Style.Normal, &Style.Hovered, &Style.Pressed, &Style.Disabled})
	{
		NAButtonPrivate::ApplyCornerRadius(*Brush, CornerRadius);
	}

	if (bOverrideButtonColor)
	{
		FLinearColor Hovered = FMath::Lerp(ButtonColor, FLinearColor::White, HoveredLighten);
		Hovered.A = ButtonColor.A;

		FLinearColor Pressed = ButtonColor * (1.f - PressedDarken);
		Pressed.A = ButtonColor.A;

		Style.Normal.TintColor = FSlateColor(ButtonColor);
		Style.Hovered.TintColor = FSlateColor(Hovered);
		Style.Pressed.TintColor = FSlateColor(Pressed);
	}

	// 선택된 동안은 마우스를 올리든 말든 눌린 모습을 유지한다. (Disabled는 그대로 둔다)
	if (bSelected)
	{
		Style.Normal = Style.Pressed;
		Style.Hovered = Style.Pressed;
	}

	// 선택되지 않은 동안 비활성화된 것처럼 보이게 한다. (Hovered/Pressed는 그대로 두어 클릭 가능함을 보여 준다)
	const bool bLookDisabled = bLookDisabledWhenDeselected && !bSelected;
	if (bLookDisabled)
	{
		Style.Normal = Style.Disabled;
	}

	Button_->SetStyle(Style);

	// 라벨·아이콘도 흐리게 한다. (Button_의 ColorAndOpacity는 내용물에만 곱해진다)
	FLinearColor ContentColor = BaseContentColor;
	if (bLookDisabled)
	{
		ContentColor.A *= DeselectedContentOpacity;
	}
	Button_->SetColorAndOpacity(ContentColor);
}

void UNAButton::ApplyShadow()
{
	// 버튼은 아래를 ShadowDepth만큼 비우고, 그림자는 위를 같은 만큼 비운다.
	// 같은 크기의 두 레이어가 ShadowDepth만큼 어긋나므로, 눌렸을 때 ShadowDepth만큼 내려가면 그림자를 정확히 덮는다.
	if (Button_)
	{
		if (UOverlaySlot* ButtonSlot = Cast<UOverlaySlot>(Button_->Slot))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
			ButtonSlot->SetVerticalAlignment(VAlign_Fill);
			ButtonSlot->SetPadding(FMargin(0.f, 0.f, 0.f, ShadowDepth));
		}
	}

	if (Image_Shadow)
	{
		// 그림자 색은 WBP에서 지정한 Tint를 유지하고, 모양만 버튼과 같게 맞춘다.
		FSlateBrush ShadowBrush = Image_Shadow->GetBrush();
		ShadowBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		NAButtonPrivate::ApplyCornerRadius(ShadowBrush, CornerRadius);
		Image_Shadow->SetBrush(ShadowBrush);

		Image_Shadow->SetVisibility(ShadowDepth > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

		if (UOverlaySlot* ShadowSlot = Cast<UOverlaySlot>(Image_Shadow->Slot))
		{
			ShadowSlot->SetHorizontalAlignment(HAlign_Fill);
			ShadowSlot->SetVerticalAlignment(VAlign_Fill);
			ShadowSlot->SetPadding(FMargin(0.f, ShadowDepth, 0.f, 0.f));
		}
	}
}

void UNAButton::ApplyContentColor()
{
	if (!bOverrideLabelColor)
	{
		return;
	}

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

void UNAButton::UpdatePressOffset()
{
	if (Button_)
	{
		// 누르는 중이거나 선택된 상태면 그림자 깊이만큼 내려가 그림자를 덮는다.
		const bool bLookPressed = bIsPressing || bSelected;
		Button_->SetRenderTranslation(FVector2D(0.f, bLookPressed ? ShadowDepth : 0.f));
	}
}
