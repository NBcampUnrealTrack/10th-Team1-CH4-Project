// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Save/NASaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "UserSettingsManager.generated.h"

/**
 * 플레이어 환경 설정(전역 볼륨, 마우스 감도, 그래픽 퀄리티)을 보관하고 엔진에 적용하는 서브시스템
 * 값은 SaveManager의 세이브(FSettingsData)에 저장되어 게임을 다시 켜도 유지된다.
 * Setter는 값을 범위 안으로 맞춘 뒤 바로 적용하고, 디스크 저장은 SaveSettings()에서 한 번에 한다.
 */
UCLASS()
class NINJAACADEMY_API UUserSettingsManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	/* USubsystem Interface */
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/* Getter */
public:
	// 전역 볼륨 (0 ~ 1)
	FORCEINLINE float GetMasterVolume() const { return SettingsData.MasterVolume; }
	// 마우스 감도 배율 (X, Y 공통)
	FORCEINLINE float GetMouseSensitivity() const { return SettingsData.MouseSensitivity; }
	// 전반적인 그래픽 퀄리티
	FORCEINLINE EGraphicsQuality GetGraphicsQuality() const { return SettingsData.GraphicsQuality; }

	// 마우스 감도 배율 범위 (GameSettingManager의 시스템 데이터)
	float GetMinMouseSensitivity() const;
	float GetMaxMouseSensitivity() const;

	/* Setter */
public:
	void SetMasterVolume(float NewMasterVolume);
	void SetMouseSensitivity(float NewMouseSensitivity);
	void SetGraphicsQuality(EGraphicsQuality NewGraphicsQuality);

	// 바뀐 값이 있으면 세이브 파일에 저장
	void SaveSettings();

	/* Apply */
private:
	void ApplyAllSettings() const;
	void ApplyMasterVolume() const;
	void ApplyGraphicsQuality() const;

	// 맵이 바뀌면(PIE 등에서 월드별 오디오 디바이스가 새로 생길 수 있음) 볼륨을 다시 적용
	void HandlePostLoadMapWithWorld(UWorld* LoadedWorld);

	// 세이브에서 읽은 값이 범위를 벗어났으면(예전 데이터, 범위 변경 등) 범위 안으로 맞춘 값을 반환
	FSettingsData SanitizeSettingsData(const FSettingsData& InSettingsData) const;

	/* Members */
private:
	FSettingsData SettingsData;

	// 마지막 저장 이후 바뀐 값이 있는지
	bool bDirty = false;

	FDelegateHandle PostLoadMapHandle;
};
