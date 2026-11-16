// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalEatingComponent.h"
#include "AI/NAAnimalBase.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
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

		// Partial이면 어설픈 메시(FailMesh)가 지정된 경우 그 메시로 변신한다.
		UStaticMesh* DisguiseMesh = ObjectDataAsset->Mesh;
		if (MiniGameResult == EMiniGameResult::Partial && IsValid(ObjectDataAsset->FailMesh))
		{
			DisguiseMesh = ObjectDataAsset->FailMesh;
		}

		ToObject(Student, DisguiseMesh);
		AddDisguisePoint(NAPlayerController, Student, DisguiseDataAsset, MiniGameResult);

		return;
	}
}

void UDisguiseManager::Disguise(ANAPlayerController* NAPlayerController, UDisguiseDataAsset* DisguiseDataAsset)
{
	if (!IsValid(NAPlayerController))
	{
		return;
	}

	if (!IsValid(DisguiseDataAsset))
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

	UDisguiseAnimalDataAsset* AnimalDataAsset = Cast<UDisguiseAnimalDataAsset>(DisguiseDataAsset);
	if (IsValid(AnimalDataAsset))
	{
		NAPlayerController->AddAnimalMappingContext();

		ToAnimal(Student, AnimalDataAsset);

		return;
	}

	UDisguiseObjectDataAsset* ObjectDataAsset = Cast<UDisguiseObjectDataAsset>(DisguiseDataAsset);
	if (IsValid(ObjectDataAsset))
	{
		ToObject(Student, ObjectDataAsset);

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

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimInstance, float CollisionHeight, float CollisionRadius, UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound)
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
	Student->SetPlayerAnimalComponent(CryMontage, EatMontage, CrySound);
	Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset)
{
	ToAnimal(Student, AnimalDataAsset->Mesh, AnimalDataAsset->AnimClass, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius, AnimalDataAsset->CryMontage, AnimalDataAsset->EatMontage, AnimalDataAsset->CrySound);

	if (UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent())
	{
		DisguiseComponent->SetPlayerForm(EPlayerFormType::Animal);
	}
}

void UDisguiseManager::ToObject(AStudentCharacter* Student, UStaticMesh* StaticMesh)
{
	UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent();
	if (!IsValid(DisguiseComponent))
	{
		return;
	}

	FObjectDisguiseData ObjectDisguiseData{};
	ObjectDisguiseData.StaticMesh = StaticMesh;
	ObjectDisguiseData.StaticMeshLocation = FVector(0.f, 0.f, -DisguiseComponent->GetDefaultCapsuleHeight());

	Student->SetPlayerSkeletalMeshVisibility(false);
	Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);

	DisguiseComponent->SetPlayerForm(EPlayerFormType::Object);
}

void UDisguiseManager::ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset)
{
	ToObject(Student, ObjectDataAsset->Mesh);
}

void UDisguiseManager::AddDisguisePoint(ANAPlayerController* NAPlayerController, AStudentCharacter* Student, UDisguiseDataAsset* DisguiseDataAsset, EMiniGameResult MiniGameResult)
{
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
