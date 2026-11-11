// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/GameInstanceSubsystem.h"

#include "SaveManager.generated.h"

class UNASaveGame;
class ANAPlayerState;
struct FPlayerData;

UCLASS()
class NINJAACADEMY_API USaveManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	/* USubsystem Interface */
protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/* Save & Load */
protected:
	void LoadGame();
	bool SaveGame();

	/* Getters */
public:
	const UNASaveGame* GetSaveGame() const;
	bool SaveNickname(const FString& Nickname);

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
