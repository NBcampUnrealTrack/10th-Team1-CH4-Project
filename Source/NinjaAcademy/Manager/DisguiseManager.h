// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Struct/DisguiseStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "DisguiseManager.generated.h"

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

	// 아래 함수는 모두 서버에서만 동작한다. 외형, 위치, 점수는 복제로 클라이언트에 반영된다.
public:
	// 변신 대상(TargetActor)으로 변신시키고 미니게임 결과에 따라 점수를 더한다. 변신하지 못했으면 false 반환
	bool Disguise(AStudentCharacter* Student, AActor* TargetActor, EMiniGameResult MiniGameResult);

	// 학생 모습으로 되돌린다.
	void Undisguise(AStudentCharacter* Student);

	void ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimClass, float CollisionHeight, float CollisionRadius, UAnimMontage* CryMontage, UAnimMontage* HiMontage, USoundBase* CrySound);
	void ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset);
	void ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset, EMiniGameResult MiniGameResult);

	// 미니게임 결과에 따라 변신 점수를 더한다. Success는 전부, Partial은 절반.
	void AddDisguisePoint(AStudentCharacter* Student, UDisguiseDataAsset* DisguiseDataAsset, EMiniGameResult MiniGameResult);
};
