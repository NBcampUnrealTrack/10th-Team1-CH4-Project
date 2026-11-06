// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NASpectatorPanelWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE(FNASpectatorTargetRequested);

UCLASS()
class NINJAACADEMY_API UNASpectatorPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetSpectatorTarget(const FText& UserName, const FText& Role, bool bCanSwitchTarget);
	void ClearSpectatorTarget();

	FNASpectatorTargetRequested OnPreviousRequested;
	FNASpectatorTargetRequested OnNextRequested;

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandlePreviousClicked();

	UFUNCTION()
	void HandleNextClicked();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_UserName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_Role;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BTN_Previous;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BTN_Next;
};
