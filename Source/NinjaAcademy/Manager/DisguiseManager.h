// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Struct/DisguiseStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "DisguiseManager.generated.h"

class ANAPlayerController;
class AStudentCharacter;
class USkeletalMesh;
class UAnimInstance;
class UDisguiseDataAsset;
class UDisguiseAnimalDataAsset;
class UDisguiseObjectDataAsset;
enum class EMiniGameResult : uint8;

UCLASS()
class NINJAACADEMY_API UDisguiseManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void Disguise(ANAPlayerController* NAPlayerController, AActor* TargetActor, EMiniGameResult MiniGameResult); // In Game
	void Disguise(ANAPlayerController* NAPlayerController, UDisguiseDataAsset* DisguiseDataAsset);               // Ready
	void Undisguise(ANAPlayerController* NAPlayerController);

	void ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimClass, float CollisionHeight, float CollisionRadius, UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound);
	void ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset);
	void ToObject(AStudentCharacter* Student, UStaticMesh* StaticMesh);
	void ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset);

	// 미니게임 결과에 따라 변신 점수를 더한다. Success는 전부, Partial은 절반.
	void AddDisguisePoint(ANAPlayerController* NAPlayerController, AStudentCharacter* Student, UDisguiseDataAsset* DisguiseDataAsset, EMiniGameResult MiniGameResult);
};
