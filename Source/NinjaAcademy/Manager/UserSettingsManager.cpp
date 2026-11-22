// Copyright OneBee Studios. All rights reserved.

#include "Manager/UserSettingsManager.h"

#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Manager/GameSettingManager.h"
#include "Manager/SaveManager.h"
#include "UObject/UObjectGlobals.h"

void UUserSettingsManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 세이브 로드와 감도 범위(시스템 데이터)가 먼저 준비되어야 한다
	Collection.InitializeDependency<USaveManager>();
	Collection.InitializeDependency<UGameSettingManager>();

	FSettingsData LoadedSettingsData;

	if (const USaveManager* SaveManager = GetGameInstance()->GetSubsystem<USaveManager>())
	{
		if (const UNASaveGame* SaveGame = SaveManager->GetSaveGame())
		{
			LoadedSettingsData = SaveGame->SettingsData;
		}
	}

	SettingsData = SanitizeSettingsData(LoadedSettingsData);

	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMapWithWorld);

	ApplyAllSettings();
}

void UUserSettingsManager::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);

	// 설정 창을 거치지 않고 바뀐 값이 남아 있으면 종료 전에 저장
	SaveSettings();

	Super::Deinitialize();
}

float UUserSettingsManager::GetMinMouseSensitivity() const
{
	const UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	return IsValid(GameSettingManager) ? GameSettingManager->GetMinMouseSensitivity() : FNASystemData().MinMouseSensitivity;
}

float UUserSettingsManager::GetMaxMouseSensitivity() const
{
	const UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	return IsValid(GameSettingManager) ? GameSettingManager->GetMaxMouseSensitivity() : FNASystemData().MaxMouseSensitivity;
}

void UUserSettingsManager::SetMasterVolume(float NewMasterVolume)
{
	NewMasterVolume = FMath::Clamp(NewMasterVolume, 0.f, 1.f);

	if (FMath::IsNearlyEqual(SettingsData.MasterVolume, NewMasterVolume))
	{
		return;
	}

	SettingsData.MasterVolume = NewMasterVolume;
	bDirty = true;

	ApplyMasterVolume();
}

void UUserSettingsManager::SetMouseSensitivity(float NewMouseSensitivity)
{
	NewMouseSensitivity = FMath::Clamp(NewMouseSensitivity, GetMinMouseSensitivity(), GetMaxMouseSensitivity());

	if (FMath::IsNearlyEqual(SettingsData.MouseSensitivity, NewMouseSensitivity))
	{
		return;
	}

	// 감도는 캐릭터가 Look 입력을 처리할 때마다 읽어 가므로 별도 적용이 필요 없다
	SettingsData.MouseSensitivity = NewMouseSensitivity;
	bDirty = true;
}

void UUserSettingsManager::SetGraphicsQuality(EGraphicsQuality NewGraphicsQuality)
{
	if (NewGraphicsQuality >= EGraphicsQuality::Count || SettingsData.GraphicsQuality == NewGraphicsQuality)
	{
		return;
	}

	SettingsData.GraphicsQuality = NewGraphicsQuality;
	bDirty = true;

	ApplyGraphicsQuality();
}

void UUserSettingsManager::SaveSettings()
{
	if (bDirty == false)
	{
		return;
	}

	USaveManager* SaveManager = GetGameInstance()->GetSubsystem<USaveManager>();
	if (IsValid(SaveManager) == false)
	{
		return;
	}

	if (SaveManager->SaveSettingsData(SettingsData))
	{
		bDirty = false;
	}
}

void UUserSettingsManager::ApplyAllSettings() const
{
	ApplyMasterVolume();
	ApplyGraphicsQuality();
}

void UUserSettingsManager::ApplyMasterVolume() const
{
	// 현재 월드의 오디오 디바이스 (PIE는 월드마다 따로일 수 있음). 아직 월드가 없으면 메인 오디오 디바이스
	FAudioDeviceHandle AudioDevice;

	if (const UWorld* World = GetGameInstance()->GetWorld())
	{
		AudioDevice = World->GetAudioDevice();
	}

	if (AudioDevice.IsValid() == false && GEngine)
	{
		AudioDevice = GEngine->GetMainAudioDevice();
	}

	if (AudioDevice.IsValid())
	{
		AudioDevice->SetTransientPrimaryVolume(SettingsData.MasterVolume);
	}
}

void UUserSettingsManager::ApplyGraphicsQuality() const
{
	UGameUserSettings* GameUserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (IsValid(GameUserSettings) == false)
	{
		return;
	}

	// EGraphicsQuality 값은 엔진 Scalability 단계와 같다 (0 = 낮음 ~ 3 = 최상)
	GameUserSettings->SetOverallScalabilityLevel(static_cast<int32>(SettingsData.GraphicsQuality));
	GameUserSettings->ApplyNonResolutionSettings();
}

void UUserSettingsManager::HandlePostLoadMapWithWorld(UWorld* LoadedWorld)
{
	if (IsValid(LoadedWorld) == false || LoadedWorld->GetGameInstance() != GetGameInstance())
	{
		return;
	}

	ApplyMasterVolume();
}

FSettingsData UUserSettingsManager::SanitizeSettingsData(const FSettingsData& InSettingsData) const
{
	FSettingsData Result = InSettingsData;

	Result.MasterVolume = FMath::Clamp(Result.MasterVolume, 0.f, 1.f);
	Result.MouseSensitivity = FMath::Clamp(Result.MouseSensitivity, GetMinMouseSensitivity(), GetMaxMouseSensitivity());

	if (Result.GraphicsQuality >= EGraphicsQuality::Count)
	{
		Result.GraphicsQuality = FSettingsData().GraphicsQuality;
	}

	return Result;
}
