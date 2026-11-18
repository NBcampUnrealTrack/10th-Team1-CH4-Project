// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAMainMenuWidget.generated.h"

class UNAButton;
class UEditableText;
class ANAPlayerState;

UCLASS()
class NINJAACADEMY_API UNAMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Host;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Find;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Join;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Quit;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Settings;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Credits;

	UFUNCTION()
	void HandleHostClicked();

	UFUNCTION()
	void HandleFindClicked();

	UFUNCTION()
	void HandleJoinClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleCreditsClicked();

private:
	void BindNicknameInput();

	UFUNCTION()
	void HandleNicknameCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	// 입력 중 글자 수 제한, 공백 제한
	UFUNCTION()
	void HandleNicknameChanged(const FText& Text);

	UPROPERTY(Transient)
	TObjectPtr<UEditableText> NicknameInput;

	// HOST 클릭할 때 표시할 위젯
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> HostMenuClass;

	// FIND 클릭할 때 표시할 위젯
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> FindMenuClass;

	// Join 클릭할 때 표시할 위젯
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> JoinPopupClass;

	UFUNCTION()
	void HandlePlayerStateReady(const ANAPlayerState* NAPlayerState);
};
