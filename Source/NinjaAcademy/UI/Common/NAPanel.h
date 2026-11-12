// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAPanel.generated.h"

class UBorder;
class UImage;

/**
 * 둥근 모서리 + 테두리 + 아래 그림자를 가진 공용 배경 패널.
 * WBP에서 Border_Body 안에 NamedSlot을 두면, 사용하는 쪽에서 내용물을 끼워 넣을 수 있다.
 * 브러시·슬롯 Padding은 모두 코드가 만들기 때문에 WBP에서는 계층과 이름만 맞추면 된다.
 * 모서리(CornerRadius)와 그림자 깊이(ShadowDepth)는 UNAButton과 같은 방식으로 동작한다.
 */
UCLASS()
class NINJAACADEMY_API UNAPanel : public UUserWidget
{
	GENERATED_BODY()

	/* UUserWidget Interfaces */
protected:
	virtual void NativePreConstruct() override;

	/* Public API */
public:
	UFUNCTION(BlueprintCallable, Category = "NAPanel")
	void SetFillColor(FLinearColor InColor);

	UFUNCTION(BlueprintPure, Category = "NAPanel")
	FLinearColor GetFillColor() const { return FillColor; }

	UFUNCTION(BlueprintCallable, Category = "NAPanel")
	void SetOutlineColor(FLinearColor InColor);

	UFUNCTION(BlueprintCallable, Category = "NAPanel|Shadow")
	void SetShowShadow(bool bInShowShadow);

	/* Helpers */
private:
	bool ShouldDrawShadow() const;
	FSlateBrush MakeRoundedBrush(const FLinearColor& InFill, const FLinearColor& InOutline, float InOutlineWidth) const;
	void ApplyBody();
	void ApplyShadow();

	/* Widgets */
protected:
	/** 패널 아래 그림자. Overlay에서 Border_Body보다 먼저(뒤에) 있어야 한다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Shadow;

	/** 둥근 바탕 + 테두리. 안에 NamedSlot을 두어 내용물을 받는다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Border_Body;

	/* Settings - Body */
protected:
	/** 바탕색. 알파값으로 반투명 카드(HUD 유리 카드)를 만든다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel")
	FLinearColor FillColor = FLinearColor::White;

	/** 테두리 색. 기본은 시안 네이비 #1F2340. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel")
	FLinearColor OutlineColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	/** 테두리 두께(px). 0이면 테두리 없음. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel", meta = (ClampMin = "0.0"))
	float OutlineWidth = 3.f;

	/** 테두리 안쪽과 내용물 사이 여백. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel")
	FMargin ContentPadding = FMargin(16.f);

	/* Settings - Shape */
protected:
	/** 모서리 반지름(px). 바탕과 그림자에 똑같이 적용된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel|Shape", meta = (ClampMin = "0.0"))
	float CornerRadius = 12.f;

	/* Settings - Shadow */
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel|Shadow")
	bool bShowShadow = true;

	/** 아래 그림자 깊이(px). 패널 아래쪽으로 이만큼 그림자가 보인다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel|Shadow", meta = (EditCondition = "bShowShadow", ClampMin = "0.0"))
	float ShadowDepth = 6.f;

	/** 그림자 색. 기본은 테두리와 같은 네이비. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAPanel|Shadow", meta = (EditCondition = "bShowShadow"))
	FLinearColor ShadowColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	/**
	 * 바탕이 반투명하면 그림자를 숨긴다.
	 * UMG는 그림자를 패널 바깥만 남기도록 잘라낼 수 없어서, 켜 두면 패널 전체 뒤로 그림자가 비쳐 보인다.
	 */
	UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "NAPanel|Shadow", meta = (EditCondition = "bShowShadow"))
	bool bHideShadowWhenTranslucent = true;
};
