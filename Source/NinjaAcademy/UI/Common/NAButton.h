// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Components/Button.h"

#include "NAButton.generated.h"

class UImage;
class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNAButton : public UUserWidget
{
	GENERATED_BODY()

	/* UUserWidget Interfaces */
protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/* Public API */
public:
	UFUNCTION(BlueprintCallable, Category = "NAButton")
	void SetLabelText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "NAButton")
	FText GetLabelText() const { return LabelText; }

	/** 버튼 바탕색을 바꾼다. Hovered/Pressed 색은 이 색에서 자동으로 계산된다. */
	UFUNCTION(BlueprintCallable, Category = "NAButton|Color")
	void SetButtonColor(FLinearColor InColor);

	UFUNCTION(BlueprintCallable, Category = "NAButton|Color")
	void SetLabelColor(FSlateColor InColor);

	/** 텍스트 왼쪽 아이콘을 바꾼다. nullptr이면 아이콘을 숨긴다. (Texture2D 또는 Material) */
	UFUNCTION(BlueprintCallable, Category = "NAButton|Icon")
	void SetIcon(UObject* InIconResource);

	/** 아이콘+텍스트 묶음을 버튼 안에서 어느 쪽에 둘지 정한다. */
	UFUNCTION(BlueprintCallable, Category = "NAButton|Layout")
	void SetContentAlignment(EHorizontalAlignment InAlignment);

	/* Button Events */
public:
	UPROPERTY(BlueprintAssignable, Category = "NAButton|Event")
	FOnButtonClickedEvent OnClicked;

	UPROPERTY(BlueprintAssignable, Category = "NAButton|Event")
	FOnButtonPressedEvent OnPressed;

	UPROPERTY(BlueprintAssignable, Category = "NAButton|Event")
	FOnButtonReleasedEvent OnReleased;

	UPROPERTY(BlueprintAssignable, Category = "NAButton|Event")
	FOnButtonHoverEvent OnHovered;

	UPROPERTY(BlueprintAssignable, Category = "NAButton|Event")
	FOnButtonHoverEvent OnUnhovered;

	/* Button Event Handlers */
protected:
	UFUNCTION()
	void HandleClicked();

	UFUNCTION()
	void HandlePressed();

	UFUNCTION()
	void HandleReleased();

	UFUNCTION()
	void HandleHovered();

	UFUNCTION()
	void HandleUnhovered();

	/* Helpers */
private:
	void ApplyLabel();
	void ApplyIcon();
	void ApplyAlignment();
	void ApplyColors();
	void SetPressedVisual(bool bPressed);

	/* Widgets */
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_;

	/** 없으면 라벨 없는 버튼(아이콘 전용 등)으로 동작한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Label;

	/** 텍스트 왼쪽 아이콘. 없으면 아이콘 기능 없이 동작한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon;

	/* Settings */
protected:
	/** 인스턴스마다 디자이너에서 지정하는 버튼 글자. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton")
	FText LabelText;

	/** 텍스트 왼쪽에 표시할 아이콘(선택). 비워 두면 아이콘 자리가 사라지고 텍스트만 남는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Icon", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TObjectPtr<UObject> IconResource;

	/** 아이콘 표시 크기(px). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Icon")
	FVector2D IconSize = FVector2D(24.f, 24.f);

	/** 아이콘+텍스트 묶음의 가로 정렬. 텍스트 줄 정렬(Justification)도 같은 방향으로 맞춘다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Layout", meta = (ValidEnumValues = "HAlign_Left, HAlign_Center, HAlign_Right"))
	TEnumAsByte<EHorizontalAlignment> ContentAlignment = HAlign_Center;

	UPROPERTY(EditAnywhere, Category = "NAButton|Color", meta = (InlineEditConditionToggle))
	bool bOverrideButtonColor = false;

	/**
	 * 버튼 바탕(채우기)색. 체크하지 않으면 WBP에서 Button_에 지정한 스타일을 그대로 쓴다.
	 * 테두리(Outline)와 Disabled 상태는 WBP 스타일을 유지한다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Color", meta = (EditCondition = "bOverrideButtonColor"))
	FLinearColor ButtonColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "NAButton|Color", meta = (InlineEditConditionToggle))
	bool bOverrideLabelColor = false;

	/** 라벨 글자색. 아이콘에도 같은 색을 입힌다. 체크하지 않으면 WBP에서 지정한 색을 쓴다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Color", meta = (EditCondition = "bOverrideLabelColor"))
	FSlateColor LabelColor = FSlateColor(FLinearColor::White);

	/** Hovered일 때 바탕색을 흰색 쪽으로 섞는 비율. */
	UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "NAButton|Color", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HoveredLighten = 0.15f;

	/** Pressed일 때 바탕색을 어둡게 하는 비율. */
	UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "NAButton|Color", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PressedDarken = 0.5f;

	/** 눌렀을 때 버튼이 아래로 내려가 그림자를 덮는 거리(px). 0이면 효과 없음. */
	UPROPERTY(EditAnywhere, Category = "NAButton|Press", meta = (ClampMin = "0.0"))
	float PressedOffsetY = 4.f;
};
