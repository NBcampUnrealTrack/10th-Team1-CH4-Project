// Copyright OneBee Studios. All rights reserved.

#include "UI/NACrosshairWidget.h"

#include "Components/Image.h"
#include "Manager/PlayerEventManager.h"

void UNACrosshairWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	ApplyImageResource(Img_Crosshair, CrosshairResource, CrosshairSize);
	ApplyImageResource(Img_HitMarker, HitMarkerResource, HitMarkerSize);
}

void UNACrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 디자이너에서는 배치를 볼 수 있게 히트 마커를 보여 두고, 게임에서는 맞히기 전까지 숨긴다.
	HideHitMarker();

	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwningPlayer()))
	{
		PlayerEventManager->OnProfessorHitStudent.AddUObject(this, &ThisClass::HandleProfessorHitStudent);
	}
}

void UNACrosshairWidget::NativeDestruct()
{
	if (UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwningPlayer()))
	{
		PlayerEventManager->OnProfessorHitStudent.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UNACrosshairWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bHitMarkerActive)
	{
		UpdateHitMarker(InDeltaTime);
	}
}

void UNACrosshairWidget::HandleProfessorHitStudent()
{
	ShowHitMarker();
}

void UNACrosshairWidget::ShowHitMarker()
{
	if (IsValid(Img_HitMarker) == false)
	{
		return;
	}

	bHitMarkerActive = true;
	HitMarkerElapsed = 0.f;

	Img_HitMarker->SetRenderOpacity(1.f);
	Img_HitMarker->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNACrosshairWidget::HideHitMarker()
{
	bHitMarkerActive = false;
	HitMarkerElapsed = 0.f;

	if (IsValid(Img_HitMarker))
	{
		Img_HitMarker->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UNACrosshairWidget::UpdateHitMarker(float InDeltaTime)
{
	HitMarkerElapsed += InDeltaTime;

	// 완전히 보이는 시간 동안은 불투명하게 유지
	if (HitMarkerElapsed < HitMarkerDisplayTime)
	{
		return;
	}

	// 페이드 아웃 시간 동안 1 → 0으로 투명해진다.
	const float FadeElapsed = HitMarkerElapsed - HitMarkerDisplayTime;
	if (HitMarkerFadeOutTime <= 0.f || FadeElapsed >= HitMarkerFadeOutTime)
	{
		HideHitMarker();
		return;
	}

	if (IsValid(Img_HitMarker))
	{
		Img_HitMarker->SetRenderOpacity(1.f - (FadeElapsed / HitMarkerFadeOutTime));
	}
}

void UNACrosshairWidget::ApplyImageResource(UImage* Image, UObject* Resource, const FVector2D& Size)
{
	if (IsValid(Image) == false || Resource == nullptr)
	{
		return;
	}

	Image->SetBrushResourceObject(Resource);
	Image->SetDesiredSizeOverride(Size);
}
