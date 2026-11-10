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

UCLASS()
class NINJAACADEMY_API UDisguiseManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void Disguise(ANAPlayerController* NAPlayerController, AActor* TargetActor);                   // In Game
	void Disguise(ANAPlayerController* NAPlayerController, UDisguiseDataAsset* DisguiseDataAsset); // Ready
	void Undisguise(ANAPlayerController* NAPlayerController);

	void ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimClass, float CollisionHeight, float CollisionRadius, UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound);
	void ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset);
	void ToObject(AStudentCharacter* Student, UStaticMesh* StaticMesh);
	void ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset);

	void AddDisguisePoint(ANAPlayerController* NAPlayerController, AStudentCharacter* Student, UDisguiseDataAsset* DisguiseDataAsset);
};
