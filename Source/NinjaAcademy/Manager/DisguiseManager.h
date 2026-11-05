// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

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
	void Disguise(ANAPlayerController* NAPlayerController, AActor* TargetActor);
	void Disguise(ANAPlayerController* NAPlayerController, UDisguiseDataAsset* DisguiseDataAsset);
	void Undisguise(ANAPlayerController* NAPlayerController);

	void ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimClass, float CollisionHeight, float CollisionRadius);
	void ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset);
	void ToObject(AStudentCharacter* Student, UStaticMesh* StaticMesh);
	void ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset);
};
