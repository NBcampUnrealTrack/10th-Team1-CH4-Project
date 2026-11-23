// Copyright OneBee Studios. All rights reserved.

#include "UI/Common/NAProgressBar.h"

#include "Components/ProgressBar.h"

void UNAProgressBar::NativePreConstruct()
{
	Super::NativePreConstruct();

	// PreConstruct는 디자이너 미리보기에서도 호출되므로 설정값이 에디터에 바로 보인다.
	ApplyStyle();
	ApplyPercent();
}

void UNAProgressBar::SetPercent(float InPercent)
{
	Percent = FMath::Clamp(InPercent, 0.f, 1.f);
	ApplyPercent();
}

bool UNAProgressBar::IsComplete() const
{
	return Percent >= 1.f - KINDA_SMALL_NUMBER;
}

void UNAProgressBar::SetFillColors(FLinearColor InFillColor, FLinearColor InCompleteFillColor)
{
	FillColor = InFillColor;
	CompleteFillColor = InCompleteFillColor;
	ApplyPercent();
}

void UNAProgressBar::SetBackgroundColor(FLinearColor InColor)
{
	BackgroundColor = InColor;
	ApplyStyle();
}

void UNAProgressBar::SetOutline(FLinearColor InColor, float InWidth)
{
	OutlineColor = InColor;
	OutlineWidth = FMath::Max(0.f, InWidth);
	ApplyStyle();
}

void UNAProgressBar::SetCornerRadius(float InRadius)
{
	CornerRadius = FMath::Max(0.f, InRadius);
	ApplyStyle();
}

void UNAProgressBar::SetRoundFillEnd(bool bInRoundFillEnd)
{
	bRoundFillEnd = bInRoundFillEnd;
	ApplyStyle();
}

FSlateBrush UNAProgressBar::MakeRoundedBrush(const FLinearColor& InFill, const FLinearColor& InOutline, float InOutlineWidth, float InRadius) const
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(InFill);
	Brush.OutlineSettings = FSlateBrushOutlineSettings(InRadius, FSlateColor(InOutline), InOutlineWidth);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	return Brush;
}

void UNAProgressBar::ApplyStyle()
{
	if (!ProgressBar_)
	{
		return;
	}

	// SProgressBar는 채우기를 BorderPadding만큼 안쪽에 그리지 않고 막대 전체 크기로 그린 뒤 잘라 내기만 한다.
	// 그래서 채우기 브러시에 막대 테두리와 같은 두께의 투명 테두리를 주어, 브러시 스스로 안쪽에만 색을 칠하게 한다.
	// 둥근 상자는 안쪽 채우기 반지름을 (CornerRadius - 두께)로 자동으로 줄이므로 트랙의 안쪽 선과 정확히 맞는다.
	// 투명 테두리는 흰색 기반으로 두어 가장자리 안티앨리어싱에 어두운 테가 생기지 않게 한다.
	const FLinearColor ClearOutline(1.f, 1.f, 1.f, 0.f);

	// 채우기 브러시는 흰색으로 두고, 실제 색은 FillColorAndOpacity(Tint에 곱해짐)로 입힌다.
	const FSlateBrush TrackBrush = MakeRoundedBrush(BackgroundColor, OutlineColor, OutlineWidth, CornerRadius);
	const FSlateBrush FillBrush = MakeRoundedBrush(FLinearColor::White, ClearOutline, OutlineWidth, CornerRadius);

	FProgressBarStyle Style;
	Style.SetBackgroundImage(TrackBrush);
	Style.SetFillImage(FillBrush);
	Style.SetMarqueeImage(FillBrush);
	Style.SetEnableFillAnimation(false);

	ProgressBar_->SetWidgetStyle(Style);

	// 안쪽 여백은 위의 투명 테두리가 대신하므로, 잘라 내는 영역은 막대 전체로 둔다.
	// (여백을 주면 채우기의 둥근 모서리가 잘려 각지게 보인다.)
	ProgressBar_->SetBorderPadding(FVector2D::ZeroVector);

	// Scale은 브러시를 채운 길이만큼 늘려 그리므로 채워진 끝도 둥글다.
	// Mask는 전체 길이 브러시를 채운 만큼만 보여 주므로 시작 쪽은 둥글고 채워진 끝은 일자로 잘린다.
	ProgressBar_->SetBarFillStyle(bRoundFillEnd ? EProgressBarFillStyle::Scale : EProgressBarFillStyle::Mask);
}

void UNAProgressBar::ApplyPercent()
{
	if (!ProgressBar_)
	{
		return;
	}

	ProgressBar_->SetPercent(Percent);
	ProgressBar_->SetFillColorAndOpacity(IsComplete() ? CompleteFillColor : FillColor);
}
