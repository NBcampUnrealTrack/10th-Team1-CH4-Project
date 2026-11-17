// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "NinjaAcademy.h"

#include "Blueprint/UserWidget.h"

#include "MiniGameCommandSlot.generated.h"

class UImage;
class USizeBox;
class UNAPanel;

// 커맨드 슬롯의 상태
UENUM(BlueprintType)
enum class EMiniGameCommandSlotState : uint8
{
	Waiting UMETA(DisplayName = "대기"),
	Current UMETA(DisplayName = "입력 차례"),
};

// 커맨드 하나에 표시할 키 이미지
USTRUCT(BlueprintType)
struct FMiniGameCommandIcon
{
	GENERATED_BODY()

	// 키 이미지 (Texture2D 또는 Material)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TObjectPtr<UObject> Resource;
};

/**
 * 커맨드 입력창의 방향키 한 칸.
 * 외부에서는 커맨드와 상태만 넘기고, 키 이미지와 상태별 색은 이 슬롯의 설정값으로 정한다.
 */
UCLASS()
class NINJAACADEMY_API UMiniGameCommandSlot : public UUserWidget
{
	GENERATED_BODY()

protected:
	// 디자이너 미리보기에서도 상태 색을 적용
	virtual void NativePreConstruct() override;

public:
	// 입력할 커맨드에 맞는 키 이미지를 표시함.
	void SetCommand(EMiniGameCommand InCommand);

	// 슬롯 상태를 설정하고 상태에 맞는 색을 적용함.
	void SetState(EMiniGameCommandSlotState InState);

private:
	void ApplyState();

	/* Widgets */
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> SizeBox_Wrapper;

	// 키 바탕 (WBP_NAPanel, 바탕색이 상태 색으로 바뀜)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAPanel> NAPanel_Slot;

	// 키 이미지 (크기·색은 WBP 브러시 설정을 그대로 쓰고, 이미지만 바뀜)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_Command;

	/* Settings */
protected:
	// 현재 상태 (디자이너에서 바꾸면 미리보기 색이 바뀜)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandSlot")
	EMiniGameCommandSlotState State = EMiniGameCommandSlotState::Waiting;

	// 커맨드별 키 이미지 (방향마다 이미지를 따로 지정)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandSlot")
	TMap<EMiniGameCommand, FMiniGameCommandIcon> CommandIcons = {
		{EMiniGameCommand::ArrowUp, FMiniGameCommandIcon()},
		{EMiniGameCommand::ArrowDown, FMiniGameCommandIcon()},
		{EMiniGameCommand::ArrowLeft, FMiniGameCommandIcon()},
		{EMiniGameCommand::ArrowRight, FMiniGameCommandIcon()},
	};

	// 대기 중인 키 바탕색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandSlot|Color")
	FLinearColor WaitingColor = FLinearColor::FromSRGBColor(FColor(0x3A, 0x41, 0x70));

	// 지금 입력할 키 바탕색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CommandSlot|Color")
	FLinearColor CurrentColor = FLinearColor::FromSRGBColor(FColor(0x2E, 0x9E, 0x4F));
};
