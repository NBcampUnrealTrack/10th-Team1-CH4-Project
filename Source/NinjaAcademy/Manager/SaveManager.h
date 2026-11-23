// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/GameInstanceSubsystem.h"

#include "SaveManager.generated.h"

class UNASaveGame;
class ANAPlayerState;
struct FPlayerData;
struct FSettingsData;

UCLASS()
class NINJAACADEMY_API USaveManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	FORCEINLINE const UNASaveGame* GetSaveGame() const { return LoadedSaveGame; };

	// 환경 설정을 세이브에 반영하고 바로 디스크에 저장 (종료 전에 크래시가 나도 설정은 남도록)
	bool SaveSettingsData(const FSettingsData& NewSettingsData);

	/* USubsystem Interface */
protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/* Save & Load */
protected:
	void LoadGame();
	bool SaveGame();

	/* Event Handlers */
protected:
	UFUNCTION()
	void HandlePlayerNicknameUpdated(const ANAPlayerState* NAPlayerState, const FString& NewNickname);

	/* Members */
private:
	UPROPERTY()
	TObjectPtr<UNASaveGame> LoadedSaveGame;

	static const FString SaveSlotName;
	static constexpr int32 UserIndex = 0;
};
