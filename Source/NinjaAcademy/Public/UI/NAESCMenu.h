// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NAESCMenu.generated.h"

class UButton;

UCLASS()
class NINJAACADEMY_API UNAESCMenu : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleMainMenuClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BTN_Resume;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BTN_Settings;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BTN_MainMenu;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BTN_Quit;
};
