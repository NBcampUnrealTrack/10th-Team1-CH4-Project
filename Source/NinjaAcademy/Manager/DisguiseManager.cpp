// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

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

		// Student->GetMesh()->SetSkeletalMesh(AnimalDataAsset->Mesh);
		Student->SetPlayerSkeletalMesh(AnimalDataAsset->Mesh, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius);
		Student->GetMesh()->SetAnimInstanceClass(AnimalDataAsset->AnimClass);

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

		// Student->GetMesh()->SetSkeletalMesh(nullptr);
		Student->SetPlayerSkeletalMesh(nullptr, -1.f, -1.f);
		Student->SetDisguiseStaticMesh(ObjectDataAsset->Mesh);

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
		// Student->GetMesh()->SetSkeletalMesh(AnimalDataAsset->Mesh);
		Student->SetPlayerSkeletalMesh(AnimalDataAsset->Mesh, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius);
		Student->GetMesh()->SetAnimInstanceClass(AnimalDataAsset->AnimClass);

		return;
	}

	UDisguiseObjectDataAsset* ObjectDataAsset = Cast<UDisguiseObjectDataAsset>(DisguiseDataAsset);
	if (IsValid(ObjectDataAsset))
	{
		// Student->GetMesh()->SetSkeletalMesh(nullptr);
		Student->SetPlayerSkeletalMesh(nullptr, -1.f, -1.f);
		Student->SetDisguiseStaticMesh(ObjectDataAsset->Mesh);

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

	// Student->GetMesh()->SetSkeletalMesh(DisguiseComponent->GetDefaultSkeletalMesh());
	Student->SetPlayerSkeletalMesh(DisguiseComponent->GetDefaultSkeletalMesh(), DisguiseComponent->GetDefaultCapsuleHeight(), DisguiseComponent->GetDefaultCapsuleRadius());
	Student->GetMesh()->SetAnimInstanceClass(DisguiseComponent->GetDefaultAnimClass());
	Student->SetDisguiseStaticMesh(nullptr);
}
