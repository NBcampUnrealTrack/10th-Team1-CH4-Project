// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Data/Enum/SkillType.h"

#include "NASkillSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UNAPanel;
class UNAProgressBar;

UCLASS()
class NINJAACADEMY_API UNASkillSlotWidget : public UUserWidget
{
	GENERATED_BODY()

	/* UUserWidget Interfaces */
protected:
	// 이름·키 표시 및 준비 상태로 초기화 (디자이너 미리보기 포함)
	virtual void NativePreConstruct() override;

	// 쿨타임 이벤트 구독 및 현재 쿨타임 상태 동기화
	virtual void NativeConstruct() override;

	// 이벤트 구독 해제
	virtual void NativeDestruct() override;

	// 쿨타임 중일 때만 막대와 남은 초 갱신
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/* Event Handlers */
protected:
	// 쿨타임 시작 이벤트 핸들러
	void HandleSkillCooldownStarted(ESkillType InSkill, float Duration);

	// 쿨타임 조기 종료 이벤트 핸들러
	void HandleSkillCooldownReset(ESkillType InSkill);

	/* Helpers */
protected:
	// 준비 완료 상태로 전환
	void EnterReady();

	// 쿨타임 상태로 전환 (EndTime이 이미 지났으면 준비 완료)
	void EnterCooling(double InEndTime, float InDuration);

	// 남은 시간으로 막대·초 갱신, 끝났으면 준비 완료로 전환
	void UpdateCooling();

	// 현재 월드 시간 (PlayerEventManager와 같은 기준)
	double GetWorldTime() const;

	// 필수 위젯(BindWidget)이 모두 연결됐는지
	bool AreWidgetsBound() const;

	/* Widgets */
protected:
	// 슬롯 상자 (WBP_NAPanel, 바탕색만 상태에 따라 변경)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAPanel> NAPanel_Slot;

	// 스킬 이름 (ESkillType의 DisplayName)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Name;

	// 키 아이콘 (F, 좌클릭, R 등)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Key;

	// 쿨타임 중 가운데 큰 숫자
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Seconds;

	// 아래 상태 글자 ("준비 완료" / "N초 남음")
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Status;

	// 쿨타임 막대 (0 → 1로 다시 차오름)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAProgressBar> NAPB_Cooldown;

	/* Settings */
protected:
	// 이 슬롯이 표시할 스킬
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot")
	ESkillType Skill = ESkillType::None;

	// 키 아이콘 이미지 (Texture2D 또는 Material)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TObjectPtr<UObject> KeyIconResource;

	// 키 아이콘 크기 (px)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot")
	FVector2D KeyIconSize = FVector2D(32.f, 32.f);

	// 사용 가능 상태 배경색 (알파 1 유지: 반투명이면 NAPanel 그림자가 숨겨짐)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Color")
	FLinearColor ReadyColor = FLinearColor(FColor::FromHex(TEXT("7BD84E")));

	// 쿨타임 상태 배경색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Color")
	FLinearColor CoolingColor = FLinearColor(FColor::FromHex(TEXT("A7ADBD")));

	// 쿨타임 중 이름 투명도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Color", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CoolingNameOpacity = 0.5f;

	/* State */
protected:
	bool bIsCooling = false;

	// 다시 사용 가능해지는 월드 시간
	double CooldownEndTime = 0.0;

	// 전체 쿨타임 길이
	float CooldownDuration = 0.f;

	// 마지막으로 표시한 남은 초 (바뀔 때만 텍스트 갱신)
	int32 DisplayedSeconds = INDEX_NONE;
};
