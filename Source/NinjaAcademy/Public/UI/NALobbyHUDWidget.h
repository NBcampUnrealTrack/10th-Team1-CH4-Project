// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NALobbyHUDWidget.generated.h"

class AGameStateBase;
class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNALobbyHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void HandleGameStateSet(AGameStateBase* GameState);
	void HandlePlayerCountUpdated(int32 PlayerCount);
	void RefreshReadyCount();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_ReadyCount;
};
