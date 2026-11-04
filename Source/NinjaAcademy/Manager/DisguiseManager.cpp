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

		Student->GetMesh()->SetSkeletalMesh(AnimalDataAsset->Mesh);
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

		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, *ObjectDataAsset->Mesh->GetName());

		Student->GetMesh()->SetSkeletalMesh(nullptr);
		Student->SetDisguiseStaticMesh(ObjectDataAsset->Mesh);

		return;
	}
}

void UDisguiseManager::Disguise(ANAPlayerController* NAPlayerController, USkeletalMesh* SkeletalMesh, TSubclassOf<UAnimInstance> AnimClass)
{
	if (!IsValid(NAPlayerController))
	{
		return;
	}

	if (!IsValid(SkeletalMesh))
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

	Student->GetMesh()->SetSkeletalMesh(SkeletalMesh);
	Student->GetMesh()->SetAnimInstanceClass(AnimClass);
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

	Student->GetMesh()->SetSkeletalMesh(DisguiseComponent->GetDefaultSkeletalMesh());
	Student->GetMesh()->SetAnimInstanceClass(DisguiseComponent->GetDefaultAnimClass());
	Student->SetDisguiseStaticMesh(nullptr);
}
