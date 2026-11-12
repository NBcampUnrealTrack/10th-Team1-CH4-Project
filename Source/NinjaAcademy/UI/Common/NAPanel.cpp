// Copyright OneBee Studios. All rights reserved.

#include "UI/Common/NAPanel.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/OverlaySlot.h"

void UNAPanel::NativePreConstruct()
{
	Super::NativePreConstruct();

	// PreConstruct는 디자이너 미리보기에서도 호출되므로 설정값이 에디터에 바로 보인다.
	ApplyBody();
	ApplyShadow();
}

void UNAPanel::SetFillColor(FLinearColor InColor)
{
	FillColor = InColor;
	ApplyBody();
	ApplyShadow(); // 투명도에 따라 그림자 표시 여부가 바뀐다.
}

void UNAPanel::SetOutlineColor(FLinearColor InColor)
{
	OutlineColor = InColor;
	ApplyBody();
}

void UNAPanel::SetShowShadow(bool bInShowShadow)
{
	bShowShadow = bInShowShadow;
	ApplyBody();
	ApplyShadow();
}

bool UNAPanel::ShouldDrawShadow() const
{
	if (!bShowShadow || ShadowDepth <= 0.f)
	{
		return false;
	}

	const bool bTranslucent = FillColor.A < 1.f - KINDA_SMALL_NUMBER;
	return !(bHideShadowWhenTranslucent && bTranslucent);
}

FSlateBrush UNAPanel::MakeRoundedBrush(const FLinearColor& InFill, const FLinearColor& InOutline, float InOutlineWidth) const
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(InFill);
	Brush.OutlineSettings = FSlateBrushOutlineSettings(CornerRadius, FSlateColor(InOutline), InOutlineWidth);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	return Brush;
}

void UNAPanel::ApplyBody()
{
	if (!Border_Body)
	{
		return;
	}

	Border_Body->SetBrush(MakeRoundedBrush(FillColor, OutlineColor, OutlineWidth));
	Border_Body->SetBrushColor(FLinearColor::White); // BrushColor는 Tint에 곱해지므로 흰색으로 고정
	Border_Body->SetPadding(ContentPadding);

	// 그림자 깊이만큼 아래를 비워, 그 자리에 그림자가 보이게 한다.
	if (UOverlaySlot* BodySlot = Cast<UOverlaySlot>(Border_Body->Slot))
	{
		BodySlot->SetHorizontalAlignment(HAlign_Fill);
		BodySlot->SetVerticalAlignment(VAlign_Fill);
		BodySlot->SetPadding(FMargin(0.f, 0.f, 0.f, ShouldDrawShadow() ? ShadowDepth : 0.f));
	}
}

void UNAPanel::ApplyShadow()
{
	if (!Image_Shadow)
	{
		return;
	}

	const bool bDrawShadow = ShouldDrawShadow();

	Image_Shadow->SetBrush(MakeRoundedBrush(ShadowColor, ShadowColor, 0.f));
	Image_Shadow->SetVisibility(bDrawShadow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	// 바탕과 같은 크기로 ShadowDepth만큼 아래로 어긋나게 둔다(NAButton과 같은 방식).
	if (UOverlaySlot* ShadowSlot = Cast<UOverlaySlot>(Image_Shadow->Slot))
	{
		ShadowSlot->SetHorizontalAlignment(HAlign_Fill);
		ShadowSlot->SetVerticalAlignment(VAlign_Fill);
		ShadowSlot->SetPadding(FMargin(0.f, bDrawShadow ? ShadowDepth : 0.f, 0.f, 0.f));
	}
}
