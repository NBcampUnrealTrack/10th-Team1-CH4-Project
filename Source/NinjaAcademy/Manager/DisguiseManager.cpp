// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalHiComponent.h"
#include "AI/NAAnimalBase.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/MiniGameResult.h"
#include "Data/Struct/DisguiseStruct.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "Disguise/DataAsset/DisguiseObjectDataAsset.h"
#include "Disguise/DataAsset/DisguisePointRow.h"
#include "Disguise/NADisguiseObject.h"
#include "Kismet/KismetSystemLibrary.h"

void UDisguiseManager::Disguise(ANAPlayerController* NAPlayerController, AActor* TargetActor, EMiniGameResult MiniGameResult)
{
	if (!IsValid(NAPlayerController) || !IsValid(TargetActor))
	{
		return;
	}

	ANAPlayerCharacter* PossessingCharacter = NAPlayerController->GetPossessingCharacter();
	if (!IsValid(PossessingCharacter))
	{
		return;
	}

	AStudentCharacter* Student = Cast<AStudentCharacter>(PossessingCharacter);
	if (!IsValid(Student))
	{
		return;
	}

	// 변신 후 모습이 주변과 겹치지 않는 가장 가까운 자리/회전으로 옮김 (지금 자리가 괜찮으면 그대로)
	// 미니게임 동안 주변이 바뀌어 자리가 없어졌으면 그냥 지금 자리에서 변신
	FVector DisguiseLocation;
	FRotator DisguiseRotation;
	if (TargetActor->Implements<UDisguisableInterface>() && IDisguisableInterface::Execute_CanDisguise(TargetActor, Student, DisguiseLocation, DisguiseRotation))
	{
		Student->MoveToDisguiseLocation(DisguiseLocation, DisguiseRotation);
	}

	// change mesh and anim instance
	ANAAnimalBase* Animal = Cast<ANAAnimalBase>(TargetActor);
	if (IsValid(Animal))
	{
		UDisguiseDataAsset* DisguiseDataAsset = Animal->GetDisguiseDataAsset_Implementation();
		if (!IsValid(DisguiseDataAsset))
		{
			return;
		}

		UDisguiseAnimalDataAsset* AnimalDataAsset = Cast<UDisguiseAnimalDataAsset>(DisguiseDataAsset);
		if (!IsValid(AnimalDataAsset))
		{
			return;
		}

		NAPlayerController->AddAnimalMappingContext();

		ToAnimal(Student, AnimalDataAsset);
		AddDisguisePoint(NAPlayerController, Student, DisguiseDataAsset, MiniGameResult);

		return;
	}

	ANADisguiseObject* Object = Cast<ANADisguiseObject>(TargetActor);
	if (IsValid(Object))
	{
		UDisguiseDataAsset* DisguiseDataAsset = Object->GetDisguiseDataAsset_Implementation();
		if (!IsValid(DisguiseDataAsset))
		{
			return;
		}

		UDisguiseObjectDataAsset* ObjectDataAsset = Cast<UDisguiseObjectDataAsset>(DisguiseDataAsset);
		if (!IsValid(ObjectDataAsset))
		{
			return;
		}

		ToObject(Student, ObjectDataAsset);
		AddDisguisePoint(NAPlayerController, Student, DisguiseDataAsset, MiniGameResult);

		return;
	}
}

void UDisguiseManager::Undisguise(ANAPlayerController* NAPlayerController)
{
	if (!IsValid(NAPlayerController))
	{
		return;
	}

	ANAPlayerCharacter* PossessingCharacter = NAPlayerController->GetPossessingCharacter();
	if (!IsValid(PossessingCharacter))
	{
		return;
	}

	AStudentCharacter* Student = Cast<AStudentCharacter>(PossessingCharacter);
	if (!IsValid(Student))
	{
		return;
	}

	UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent();
	if (!IsValid(DisguiseComponent))
	{
		return;
	}

	NAPlayerController->RemoveAnimalMappingContext();

	ToAnimal(
		Student,
		DisguiseComponent->GetDefaultSkeletalMesh(),
		DisguiseComponent->GetDefaultAnimClass(),
		DisguiseComponent->GetDefaultCapsuleHeight(),
		DisguiseComponent->GetDefaultCapsuleRadius(),
		nullptr,
		nullptr,
		nullptr);

	DisguiseComponent->SetPlayerForm(EPlayerFormType::Student);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimInstance, float CollisionHeight, float CollisionRadius, UAnimMontage* CryMontage, UAnimMontage* HiMontage, USoundBase* CrySound)
{
	FAnimalDisguiseData AnimalDisguiseData{};
	AnimalDisguiseData.SkeletalMesh = SkeletalMesh;
	AnimalDisguiseData.SkeletalMeshLocation = FVector(0.f, 0.f, -CollisionHeight);
	AnimalDisguiseData.CollisionHeight = CollisionHeight;
	AnimalDisguiseData.CollisionRadius = CollisionRadius;
	AnimalDisguiseData.AnimClass = AnimInstance;

	FObjectDisguiseData ObjectDisguiseData{};
	ObjectDisguiseData.StaticMesh = nullptr;

	Student->SetPlayerAnimalDisguiseData(AnimalDisguiseData);
	Student->SetPlayerSkeletalMeshVisibility(true);
	Student->SetPlayerAnimalComponent(CryMontage, HiMontage, CrySound);
	Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);

	FVector NicknameLocation = FVector(0.f, 0.f, CollisionHeight);
	Student->SetNicknameLocation(NicknameLocation);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset)
{
	ToAnimal(Student, AnimalDataAsset->Mesh, AnimalDataAsset->AnimClass, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius, AnimalDataAsset->CryMontage, AnimalDataAsset->HiMontage, AnimalDataAsset->CrySound);

	if (UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent())
	{
		DisguiseComponent->SetPlayerForm(EPlayerFormType::Animal);
	}
}

void UDisguiseManager::ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset)
{
	UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent();
	if (!IsValid(DisguiseComponent))
	{
		return;
	}

	FObjectDisguiseData ObjectDisguiseData{};
	ObjectDisguiseData.StaticMesh = ObjectDataAsset->Mesh;
	ObjectDisguiseData.StaticMeshHeight = ObjectDataAsset->MeshHeight;

	Student->SetPlayerSkeletalMeshVisibility(false);
	Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);

	FVector NicknameLocation = FVector(0.f, 0.f, ObjectDataAsset->MeshHeight);
	Student->SetNicknameLocation(NicknameLocation);

	DisguiseComponent->SetPlayerForm(EPlayerFormType::Object);
}

void UDisguiseManager::AddDisguisePoint(ANAPlayerController* NAPlayerController, AStudentCharacter* Student, UDisguiseDataAsset* DisguiseDataAsset, EMiniGameResult MiniGameResult)
{
	// 게임 진행(Play) 중에만 점수/기록. 준비 시간에 변신한 건 기록도 안 남겨서 게임 시작 후 같은 대상으로 다시 점수 받을 수 있게
	const ANAGameState* NAGameState = Student->GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState) || NAGameState->GetGamePhase() != EGamePhase::Play)
	{
		return;
	}

	ANAPlayerState* NAPlayerState = NAPlayerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent();
	if (!IsValid(DisguiseComponent))
	{
		return;
	}

	UDataTable* DisguiseDataTable = DisguiseComponent->GetDisguiseDataTable();
	if (!IsValid(DisguiseDataTable))
	{
		return;
	}

	FName DisguiseID = DisguiseDataAsset->DisguiseID;

	FDisguisePointRow* DisguisePointRow = DisguiseDataTable->FindRow<FDisguisePointRow>(DisguiseID, TEXT("Find Disguise ID"));
	if (!DisguisePointRow)
	{
		return;
	}

	// 미니게임 결과에 따라 획득 점수를 정한다. Success는 전부, Partial은 절반(정수 나눗셈의 몫).
	int32 EarnedPoint = 0;
	switch (MiniGameResult)
	{
	case EMiniGameResult::Success:
		EarnedPoint = DisguisePointRow->Point;
		break;
	case EMiniGameResult::Partial:
		EarnedPoint = DisguisePointRow->Point / 2;
		break;
	default:
		break;
	}

	// 0점이면 기록하지 않는다. 기록하면 변신 목록에서 완료한 대상으로 표시된다.
	if (EarnedPoint > 0)
	{
		NAPlayerState->SetDisguisePoint(DisguiseID, EarnedPoint);
	}
}
