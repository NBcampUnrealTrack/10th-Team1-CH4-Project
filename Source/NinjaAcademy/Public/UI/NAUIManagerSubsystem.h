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
		// 새로운 UI 화면 표시
		UFUNCTION(BlueprintCallable, Category = "UI")
		UUserWidget* ShowScreen(TSubclassOf<UUserWidget> WidgetClass);

		// 현재 UI 화면 닫기
		UFUNCTION(BlueprintCallable, Category = "UI")
		void CloseCurrentScreen();

		// 현재 표시 중인 UI 반환
		UFUNCTION(BlueprintPure, Category = "UI")
		UUserWidget* GetCurrentScreen() const;

		private:
			// 현재 화면에 표시 중인 위젯
			UPROPERTY(Transient)
			TObjectPtr<UUserWidget> CurrentScreen = nullptr;
};
