// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "NAUIManagerSubsystem.generated.h"

class UUserWidget;

UCLASS()
class NINJAACADEMY_API UNAUIManagerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

	public:
		// UI 화면 표시
		UFUNCTION(BlueprintCallable, Category = "UI")
		UUserWidget* ShowScreen(TSubclassOf<UUserWidget> WidgetClass);

		// HUD 표시
		UFUNCTION(BlueprintCallable, Category = "UI")
		UUserWidget* ShowHUD(TSubclassOf<UUserWidget> WidgetClass);

		// 커맨드 입력 표시
		UUserWidget* ShowCommandInput(TSubclassOf<UUserWidget> WidgetClass);


		// 현재 UI 화면 닫기
		UFUNCTION(BlueprintCallable, Category = "UI")
		void CloseCurrentScreen();

		// HUD 숨기기
		void HideHUD();

		// 커맨드 입력창 숨기기
		void HideCommandInput();

		// 현재 UI를 반환하는 Getter
		FORCEINLINE UUserWidget* GetCurrentScreen() const { return CurrentScreen.Get();}

		// 팝업 표시
		UFUNCTION(BlueprintCallable, Category = "UI")
		UUserWidget* ShowPopup(TSubclassOf<UUserWidget> WidgetClass);

		// 팝업 닫기
		UFUNCTION(BlueprintCallable, Category = "UI")
		void ClosePopup();

	private:
		// 현재 화면에 표시 중인 스크린,
		// (Transient)는 변수를 실행 중에만 사용하고 저장 데이터에는 기록하지 않음.
		UPROPERTY(Transient)
		TObjectPtr<UUserWidget> CurrentScreen = nullptr;

		// 현재 화면에 표시 중인 HUD
		UPROPERTY(Transient)
		TObjectPtr<UUserWidget> CurrentHUD = nullptr;

		// 현재 화면에 표시 중인 커맨드 입력창
		UPROPERTY(Transient)
		TObjectPtr<UUserWidget> CurrentCommandInput = nullptr;

		// 현재 화면에 표시 중인 팝업
		UPROPERTY(Transient)
		TObjectPtr<UUserWidget> CurrentPopup = nullptr;
};
