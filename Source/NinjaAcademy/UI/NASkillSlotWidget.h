// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Data/Enum/SkillType.h"

#include "NASkillSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;
class UNAPanel;
class UNAProgressBar;
enum class EGamePhase : uint8;

UCLASS()
class NINJAACADEMY_API UNASkillSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 사용 불가(잠금) 표시 전환. 잠겨도 쿨타임 막대·남은 초는 계속 표시
	// 게임 단계에 따른 잠금(bPhaseBlocked)은 따로 관리되며, 둘 중 하나라도 켜지면 잠금으로 표시한다.
	UFUNCTION(BlueprintCallable, Category = "SkillSlot")
	void SetBlocked(bool bInBlocked);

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
	void HandleSkillCooldownStarted(ESkillType InSkill, double EndServerTime, float Duration);

	// 쿨타임 조기 종료 이벤트 핸들러
	void HandleSkillCooldownReset(ESkillType InSkill);

	// 게임 phase 변경 이벤트 핸들러 (단계 잠금 갱신)
	void HandleGamePhaseUpdated(EGamePhase NewGamePhase);

	/* Helpers */
protected:
	// 잠금 표시 여부 (디자이너 잠금 또는 단계 잠금)
	FORCEINLINE bool IsBlocked() const { return bBlocked || bPhaseBlocked; }

	// 단계 잠금 전환. 바뀌면 표시를 다시 적용
	void SetPhaseBlocked(bool bInPhaseBlocked);

	// 지금 게임 단계에서 이 스킬을 잠가야 하는지
	// 스킬을 쓰는 단계(로비, 준비, 플레이) 중에 이 스킬만 쓸 수 없을 때 잠근다. (예: 준비 단계의 교수 스킬)
	bool ShouldBlockForPhase() const;

	// 현재 상태(준비 / 쿨타임)를 유지한 채 표시만 다시 적용
	void RefreshAppearance();

	// 준비 완료 상태로 전환
	void EnterReady();

	// 쿨타임 상태로 전환 (InEndServerTime이 이미 지났으면 준비 완료)
	void EnterCooling(double InEndServerTime, float InDuration);

	// 남은 시간으로 막대·초 갱신, 끝났으면 준비 완료로 전환
	void UpdateCooling();

	// 잠금 여부에 따라 바탕색·이름 투명도·잠금 덮개 적용
	void ApplyBlockedAppearance(const FLinearColor& UnblockedFillColor, float UnblockedNameOpacity);

	// 현재 서버 월드 시간 (PlayerEventManager와 같은 NAServerTime 기준)
	double GetServerTime() const;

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
	TObjectPtr<UImage> Img_Key;

	// 쿨타임 중 가운데 큰 숫자
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Seconds;

	// 아래 상태 글자 ("준비 완료" / "N초 남음" / 잠금 문구)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Status;

	// 잠금 덮개 (NAPanel_Slot 위를 덮는 반투명 배경 + 자물쇠, 잠겼을 때만 표시)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Cover_Lock;

	// 쿨타임 막대 (0 → 1로 다시 차오름)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAProgressBar> NAPB_Cooldown;

	/* Settings */
protected:
	// 이 슬롯이 표시할 스킬
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot")
	ESkillType Skill = ESkillType::None;

	// 잠긴 채로 시작 (변신 상태 패널의 변신술 슬롯처럼 항상 사용 불가인 슬롯에 체크)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot")
	bool bBlocked = false;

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

	// 잠금 상태 배경색 (쿨타임 중이어도 이 색 사용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Color")
	FLinearColor BlockedColor = FLinearColor(FColor::FromHex(TEXT("A7ADBD")));

	// 잠금 상태 이름 투명도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Color", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlockedNameOpacity = 0.5f;

	// 사용 가능 상태 문구
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Text")
	FText ReadyText = NSLOCTEXT("NASkillSlotWidget", "Ready", "준비 완료");

	// 쿨타임 상태 문구 ({0} = 남은 초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Text")
	FText CoolingFormat = NSLOCTEXT("NASkillSlotWidget", "Cooling", "{0}초 남음");

	// 잠금 상태에서 쿨타임이 끝났을 때 문구
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Text")
	FText BlockedText = NSLOCTEXT("NASkillSlotWidget", "Blocked", "해제 후 사용");

	// 게임 단계 때문에 잠겼을 때 문구 (예: 준비 단계의 교수 스킬). 디자이너 잠금(bBlocked)이 함께 켜져 있으면 BlockedText를 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillSlot|Text")
	FText PhaseBlockedText = NSLOCTEXT("NASkillSlotWidget", "PhaseBlocked", "시험 시작 후 사용");

	/* State */
protected:
	bool bIsCooling = false;

	// 지금 게임 단계에서 이 스킬을 쓸 수 없어서 잠겼는지 (GameState의 단계에서 계산)
	bool bPhaseBlocked = false;

	// 다시 사용 가능해지는 서버 월드 시간
	double CooldownEndServerTime = 0.0;

	// 전체 쿨타임 길이
	float CooldownDuration = 0.f;

	// 마지막으로 표시한 남은 초 (바뀔 때만 텍스트 갱신)
	int32 DisplayedSeconds = INDEX_NONE;
};
