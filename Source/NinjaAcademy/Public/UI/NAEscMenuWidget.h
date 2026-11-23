// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAEscMenuWidget.generated.h"

class UNAButton;

UCLASS()
class NINJAACADEMY_API UNAEscMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleMainMenuClicked();

	UFUNCTION()
	void HandleQuitClicked();

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> NABtn_Resume;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> NABtn_Settings;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> NABtn_MainMenu;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> NABtn_Quit;
};
