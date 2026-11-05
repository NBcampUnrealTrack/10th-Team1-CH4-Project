// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalEatingComponent.h"
#include "AI/NAAnimalBase.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Core/NAPlayerController.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "Disguise/DataAsset/DisguiseObjectDataAsset.h"
#include "Disguise/NADisguiseObject.h"
#include "Kismet/KismetSystemLibrary.h"

void UDisguiseManager::Disguise(ANAPlayerController* NAPlayerController, AActor* TargetActor)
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
		UDisguiseAnimalDataAsset* AnimalDataAsset = Cast<UDisguiseAnimalDataAsset>(Animal->GetDisguiseDataAsset_Implementation());
		if (!IsValid(AnimalDataAsset))
		{
			return;
		}

		NAPlayerController->AddAnimalMappingContext();

		ToAnimal(Student, AnimalDataAsset);

		return;
	}

	ANADisguiseObject* Object = Cast<ANADisguiseObject>(TargetActor);
	if (IsValid(Object))
	{
		UDisguiseObjectDataAsset* ObjectDataAsset = Cast<UDisguiseObjectDataAsset>(Object->GetDisguiseDataAsset_Implementation());
		if (!IsValid(ObjectDataAsset))
		{
			return;
		}

		ToObject(Student, ObjectDataAsset);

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
		DisguiseComponent->GetDefaultCapsuleRadius());
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimInstance, float CollisionHeight, float CollisionRadius)
{
	Student->SetPlayerSkeletalMeshVisibility(true);
	Student->SetPlayerSkeletalMesh(SkeletalMesh, CollisionHeight, CollisionRadius);
	Student->SetPlayerAnimInstance(AnimInstance);
	Student->SetDisguiseStaticMesh(nullptr);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset)
{
	Student->SetPlayerSkeletalMeshVisibility(true);
	Student->SetPlayerSkeletalMesh(AnimalDataAsset->Mesh, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius);
	Student->SetPlayerAnimInstance(AnimalDataAsset->AnimClass);
	Student->SetDisguiseStaticMesh(nullptr);

	UAnimalCryingComponent* AnimalCryingComponent = Student->GetAnimalCryingComponent();
	if (IsValid(AnimalCryingComponent))
	{
		AnimalCryingComponent->SetMontage(AnimalDataAsset->CryMontage);
		AnimalCryingComponent->SetSound(AnimalDataAsset->CrySound);
	}

	UAnimalEatingComponent* AnimalEatingComponent = Student->GetAnimalEatingComponent();
	if (IsValid(AnimalEatingComponent))
	{
		AnimalEatingComponent->SetMontage(AnimalDataAsset->EatMontage);
	}
}

void UDisguiseManager::ToObject(AStudentCharacter* Student, UStaticMesh* StaticMesh)
{
	Student->SetPlayerSkeletalMeshVisibility(false);
	Student->SetDisguiseStaticMesh(StaticMesh);
}

void UDisguiseManager::ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset)
{
	Student->SetPlayerSkeletalMeshVisibility(false);
	Student->SetDisguiseStaticMesh(ObjectDataAsset->Mesh);
}
