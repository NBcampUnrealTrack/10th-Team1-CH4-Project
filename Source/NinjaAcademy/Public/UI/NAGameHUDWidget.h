// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NAGameHUDWidget.generated.h"

class APawn;
class UWidgetSwitcher;

UENUM(BlueprintType)
enum class EGameHUDActionState : uint8
{
	Student,
	Professor,
	Animal,
	Object
};

UCLASS()
class NINJAACADEMY_API UNAGameHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void SetActionState(EGameHUDActionState ActionState);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> WS_ActionPanels;
};
