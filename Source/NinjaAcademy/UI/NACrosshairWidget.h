// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NACrosshairWidget.generated.h"

class UImage;

UCLASS()
class NINJAACADEMY_API UNACrosshairWidget : public UUserWidget
{
	GENERATED_BODY()

	/* UUserWidget Interfaces */
protected:
	// 크로스헤어·히트 마커 이미지 적용 (디자이너 미리보기 포함)
	virtual void NativePreConstruct() override;

	// 히트 이벤트 구독 및 히트 마커 숨김
	virtual void NativeConstruct() override;

	// 이벤트 구독 해제
	virtual void NativeDestruct() override;

	// 히트 마커가 보이는 동안만 투명도 갱신
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/* Event Handlers */
protected:
	// 교수가 학생(또는 로비 허수아비)을 맞힘 이벤트 핸들러
	void HandleProfessorHitStudent();

	/* Helpers */
protected:
	// 히트 마커를 처음부터 다시 보여 준다. (보이는 중에 또 맞히면 다시 불투명하게)
	void ShowHitMarker();

	// 히트 마커를 즉시 숨긴다.
	void HideHitMarker();

	// 경과 시간에 맞춰 히트 마커 투명도 갱신, 다 사라졌으면 숨김
	void UpdateHitMarker(float InDeltaTime);

	// 이미지 리소스가 지정됐으면 이미지에 적용한다. (지정하지 않으면 WBP에 설정된 이미지를 그대로 쓴다)
	static void ApplyImageResource(UImage* Image, UObject* Resource, const FVector2D& Size);

	/* Widgets */
protected:
	// 기본 크로스헤어
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_Crosshair;

	// 히트 마커 (맞혔을 때만 표시, 크로스헤어 위에 겹쳐 배치)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_HitMarker;

	/* Settings */
protected:
	// 기본 크로스헤어 이미지 (Texture2D 또는 Material). 비우면 WBP에 설정된 이미지 사용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TObjectPtr<UObject> CrosshairResource;

	// 기본 크로스헤어 크기 (px)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair")
	FVector2D CrosshairSize = FVector2D(32.f, 32.f);

	// 히트 마커 이미지 (Texture2D 또는 Material). 비우면 WBP에 설정된 이미지 사용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair|HitMarker", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TObjectPtr<UObject> HitMarkerResource;

	// 히트 마커 크기 (px)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair|HitMarker")
	FVector2D HitMarkerSize = FVector2D(32.f, 32.f);

	// 히트 마커가 완전히 보이는 시간 (초). 이 시간이 지나면 페이드 아웃 시작
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair|HitMarker", meta = (ClampMin = "0.0", Units = "s"))
	float HitMarkerDisplayTime = 0.15f;

	// 히트 마커가 페이드 아웃되는 시간 (초). 0이면 바로 사라짐
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair|HitMarker", meta = (ClampMin = "0.0", Units = "s"))
	float HitMarkerFadeOutTime = 0.25f;

	/* State */
protected:
	// 히트 마커가 보이는 중인지
	bool bHitMarkerActive = false;

	// 히트 마커를 보여 준 뒤 지난 시간 (초)
	float HitMarkerElapsed = 0.f;
};
