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
	/** 빈 텍스트를 넣으면 라벨이 숨겨지고 아이콘만 남는다. */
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

	/**
	 * 선택 상태를 바꾼다. 선택된 버튼은 눌린 모습(Pressed 브러시 + ShadowDepth만큼 내려감)을 유지한다.
	 * 클릭 이벤트는 그대로 발생하므로, 어느 버튼을 선택할지는 사용하는 쪽에서 정한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "NAButton|Selection")
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintPure, Category = "NAButton|Selection")
	bool IsSelected() const { return bSelected; }

	/**
	 * 켜면 선택되지 않은 동안 비활성화된 것처럼 보인다. (Disabled 브러시 + 내용물 흐리게)
	 * 실제로 비활성화되지는 않으므로 클릭하여 선택할 수 있다. (공개/비공개처럼 하나만 고르는 버튼용)
	 */
	UFUNCTION(BlueprintCallable, Category = "NAButton|Selection")
	void SetLookDisabledWhenDeselected(bool bInLookDisabled);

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
	bool HasLabel() const;
	bool HasIcon() const;
	void ApplyLabel();
	void ApplyIcon();
	void ApplySpacing();
	void ApplyAlignment();
	void ApplyButtonStyle();
	void ApplyShadow();
	void ApplyContentColor();
	void UpdatePressOffset();

	/** 마우스로 누르고 있는 중인지. 선택 상태와 합쳐 버튼을 내릴지 정한다. */
	bool bIsPressing = false;

	/**
	 * WBP에서 지정한 Button_ 원본 스타일. 선택 시 Normal/Hovered를 Pressed로 덮어쓰기 때문에,
	 * 선택이 풀릴 때 되돌릴 수 있도록 처음 한 번 저장해 두고 매번 여기서 다시 계산한다.
	 */
	UPROPERTY(Transient)
	FButtonStyle BaseStyle;

	/** WBP에서 지정한 Button_ 내용물 색. 비활성화된 것처럼 보일 때 여기서 불투명도만 낮춘다. */
	FLinearColor BaseContentColor = FLinearColor::White;

	bool bHasBaseStyle = false;

	/* Widgets */
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_;

	/** 버튼 아래 그림자. 모서리와 깊이를 버튼과 맞추기 위해 코드가 브러시·슬롯을 덮어쓴다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Shadow;

	/** 없으면 라벨 없는 버튼(아이콘 전용 등)으로 동작한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Label;

	/** 텍스트 왼쪽 아이콘. 없으면 아이콘 기능 없이 동작한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon;

	/* Settings - Label */
protected:
	/** 인스턴스마다 디자이너에서 지정하는 버튼 글자. 비워 두면 라벨이 숨겨져 아이콘 전용 버튼이 된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton")
	FText LabelText;

	UPROPERTY(EditAnywhere, Category = "NAButton|Label", meta = (InlineEditConditionToggle))
	bool bOverrideLabelFont = false;

	/** 라벨 폰트(Font Family, Typeface, Size 등). 체크하지 않으면 WBP에서 TextBlock_Label에 지정한 폰트를 쓴다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Label", meta = (EditCondition = "bOverrideLabelFont"))
	FSlateFontInfo LabelFont;

	/* Settings - Icon */
protected:
	/** 텍스트 왼쪽에 표시할 아이콘(선택). 비워 두면 아이콘 자리가 사라지고 텍스트만 남는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Icon", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TObjectPtr<UObject> IconResource;

	/** 아이콘 표시 크기(px). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Icon")
	FVector2D IconSize = FVector2D(24.f, 24.f);

	/** 아이콘과 텍스트 사이 간격(px). TextBlock_Label의 왼쪽 Padding으로 적용되며, 아이콘이 없으면 자동으로 0이 된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Icon", meta = (ClampMin = "0.0"))
	float IconSpacing = 8.f;

	/* Settings - Layout */
protected:
	/** 아이콘+텍스트 묶음의 가로 정렬. 텍스트 줄 정렬(Justification)도 같은 방향으로 맞춘다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Layout", meta = (ValidEnumValues = "HAlign_Left, HAlign_Center, HAlign_Right"))
	TEnumAsByte<EHorizontalAlignment> ContentAlignment = HAlign_Center;

	/* Settings - Shape */
protected:
	/** 모서리 반지름(px). 버튼의 모든 상태(Normal/Hovered/Pressed/Disabled)와 그림자에 똑같이 적용된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Shape", meta = (ClampMin = "0.0"))
	float CornerRadius = 12.f;

	/** 아래 그림자 깊이(px). 눌렀을 때 버튼이 내려가는 거리와 같다(눌리면 그림자를 정확히 덮는다). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Shape", meta = (ClampMin = "0.0"))
	float ShadowDepth = 6.f;

	/* Settings - Selection */
protected:
	/** 선택 상태. 켜면 눌린 모습을 유지한다. 디자이너에서 미리 켜 볼 수 있다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Selection")
	bool bSelected = false;

	/**
	 * 선택되지 않은 동안 비활성화된 모습(Normal 대신 Disabled 브러시, 내용물 흐리게)으로 보인다.
	 * 클릭은 그대로 가능하며, 마우스를 올리면 Hovered 모습이 나와 누를 수 있다는 것을 알려 준다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Selection")
	bool bLookDisabledWhenDeselected = false;

	/** 비활성화된 것처럼 보일 때 라벨·아이콘의 불투명도. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NAButton|Selection", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "bLookDisabledWhenDeselected"))
	float DeselectedContentOpacity = 0.5f;

	/* Settings - Color */
protected:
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
};
