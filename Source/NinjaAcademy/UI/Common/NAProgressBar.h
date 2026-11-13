// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAProgressBar.generated.h"

class UProgressBar;

UCLASS()
class NINJAACADEMY_API UNAProgressBar : public UUserWidget
{
	GENERATED_BODY()

	/* UUserWidget Interfaces */
protected:
	virtual void NativePreConstruct() override;

	/* Public API */
public:
	/** 진행 값(0~1)을 바꾼다. 범위를 벗어나면 0~1로 잘라 낸다. 1이 되면 채우기 색이 완료 색으로 바뀐다. */
	UFUNCTION(BlueprintCallable, Category = "NAProgressBar")
	void SetPercent(float InPercent);

	UFUNCTION(BlueprintPure, Category = "NAProgressBar")
	float GetPercent() const { return Percent; }

	/** 값이 1(완료)인지. */
	UFUNCTION(BlueprintPure, Category = "NAProgressBar")
	bool IsComplete() const;

	/** 1 미만일 때와 1일 때의 채우기 색을 함께 바꾼다. */
	UFUNCTION(BlueprintCallable, Category = "NAProgressBar|Color")
	void SetFillColors(FLinearColor InFillColor, FLinearColor InCompleteFillColor);

	/** 채워지지 않은 아래쪽(트랙) 색을 바꾼다. */
	UFUNCTION(BlueprintCallable, Category = "NAProgressBar|Color")
	void SetBackgroundColor(FLinearColor InColor);

	/** 테두리 색과 두께(px)를 바꾼다. 두께가 0이면 테두리 없음. */
	UFUNCTION(BlueprintCallable, Category = "NAProgressBar|Outline")
	void SetOutline(FLinearColor InColor, float InWidth);

	/** 모서리 반지름(px)을 바꾼다. 막대 높이의 절반 이상이면 알약 모양이 된다. */
	UFUNCTION(BlueprintCallable, Category = "NAProgressBar|Shape")
	void SetCornerRadius(float InRadius);

	/** 일부만 채워졌을 때 채워진 끝(안쪽)을 둥글게 할지 정한다. false면 일자로 잘린다. */
	UFUNCTION(BlueprintCallable, Category = "NAProgressBar|Shape")
	void SetRoundFillEnd(bool bInRoundFillEnd);

	/* Helpers */
private:
	FSlateBrush MakeRoundedBrush(const FLinearColor& InFill, const FLinearColor& InOutline, float InOutlineWidth, float InRadius) const;
	void ApplyStyle();
	void ApplyPercent();

	/* Widgets */
protected:
	/** 실제 진행 막대. 스타일·채움 방식·테두리 여백은 코드가 덮어쓴다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> ProgressBar_;

	/* Settings - Value */
protected:
	/** 진행 값(0~1). 디자이너에서 값을 바꿔 색이 바뀌는 것을 미리 볼 수 있다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float Percent = 0.5f;

	/* Settings - Color */
protected:
	/** 값이 1 미만일 때 채우기 색. 기본은 로비 준비 막대의 노랑 #FFCB3D. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar|Color")
	FLinearColor FillColor = FLinearColor(FColor::FromHex(TEXT("FFCB3D")));

	/** 값이 1일 때 채우기 색. 기본은 로비 준비 막대의 초록 #7BD84E. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar|Color")
	FLinearColor CompleteFillColor = FLinearColor(FColor::FromHex(TEXT("7BD84E")));

	/** 채워지지 않은 아래쪽(트랙) 색. 기본은 시안 연회색 #DDE3F5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar|Color")
	FLinearColor BackgroundColor = FLinearColor::FromSRGBColor(FColor(0xDD, 0xE3, 0xF5));

	/* Settings - Outline */
protected:
	/** 테두리 색. 기본은 시안 네이비 #1F2340. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar|Outline")
	FLinearColor OutlineColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	/** 테두리 두께(px). 0이면 테두리 없음. 채우기는 이 두께만큼 안쪽에 그려져 테두리를 덮지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar|Outline", meta = (ClampMin = "0.0"))
	float OutlineWidth = 2.f;

	/* Settings - Shape */
protected:
	/**
	 * 모서리 반지름(px). 트랙에 그대로 적용되고, 채우기에는 테두리 두께만큼 줄여서 적용된다.
	 * 막대 높이의 절반 이상이면 양 끝이 반원인 알약 모양이 된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar|Shape", meta = (ClampMin = "0.0"))
	float CornerRadius = 8.f;

	/**
	 * 일부만 채워졌을 때 채워진 끝(안쪽)의 모양.
	 * 켜면 채우기를 채운 길이만큼 늘려 그려 끝도 둥글다(Scale).
	 * 끄면 트랙 모양 그대로 채운 만큼만 보여 주어 끝이 일자로 잘린다(Mask).
	 * 값이 0이나 1일 때는 두 방식의 모양이 같다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAProgressBar|Shape")
	bool bRoundFillEnd = true;
};
