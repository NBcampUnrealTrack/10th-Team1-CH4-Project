// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalEatingComponent.h"
#include "AI/NAAnimalBase.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "Disguise/DataAsset/DisguiseObjectDataAsset.h"
#include "Disguise/DataAsset/DisguisePointRow.h"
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
		AddDisguisePoint(NAPlayerController, Student, DisguiseDataAsset);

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
		AddDisguisePoint(NAPlayerController, Student, DisguiseDataAsset);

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
	DisguiseComponent->SetPlayerForm(EPlayerFormType::Student);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimInstance, float CollisionHeight, float CollisionRadius)
{
	/*FAnimalDisguiseData AnimalDisguiseData{};
	AnimalDisguiseData.SkeletalMesh = SkeletalMesh;
	AnimalDisguiseData.AnimClass = AnimInstance;
	AnimalDisguiseData.CollisionHeight = CollisionHeight;
	AnimalDisguiseData.CollisionRadius = CollisionRadius;*/

	/*FObjectDisguiseData ObjectDisguiseData{};
	ObjectDisguiseData.StaticMesh = nullptr;*/

	Student->SetPlayerSkeletalMeshVisibility(true);

	Student->SetPlayerCapsuleRadius(CollisionRadius);
	Student->SetPlayerCapsuleHeight(CollisionHeight);

	// Student->SetPlayerSkeletalMesh(SkeletalMesh, CollisionHeight, CollisionRadius);
	Student->SetPlayerSkeletalMesh(SkeletalMesh);

	FVector Location = FVector(0.f, 0.f, -CollisionHeight);
	Student->SetPlayerSkeletalMeshLocation(Location);

	Student->SetPlayerAnimInstance(AnimInstance);
	// Student->SetPlayerAnimalDisguiseData(AnimalDisguiseData);
	Student->SetDisguiseStaticMesh(nullptr);
	// Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset)
{
	ToAnimal(Student, AnimalDataAsset->Mesh, AnimalDataAsset->AnimClass, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius);

	/*Student->SetPlayerSkeletalMeshVisibility(true);
	Student->SetPlayerSkeletalMesh(AnimalDataAsset->Mesh, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius);
	Student->SetPlayerAnimInstance(AnimalDataAsset->AnimClass);
	Student->SetDisguiseStaticMesh(nullptr);*/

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

	float CapsuleHeight = DisguiseComponent->GetDefaultCapsuleHeight();

	/*FObjectDisguiseData ObjectDisguiseData{};
	ObjectDisguiseData.StaticMesh = StaticMesh;
	ObjectDisguiseData.ZLocation = -CapsuleHeight;*/

	// Student->SetPlayerCapsuleHeight(10.f); // test

	Student->SetPlayerSkeletalMeshVisibility(false);
	Student->SetDisguiseStaticMesh(StaticMesh);
	Student->SetDisguiseStaticMeshZLocation(-CapsuleHeight);
	DisguiseComponent->SetPlayerForm(EPlayerFormType::Object);
	// Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);
}

void UDisguiseManager::ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset)
{
	ToObject(Student, ObjectDataAsset->Mesh);

	/*Student->SetPlayerSkeletalMeshVisibility(false);
	Student->SetDisguiseStaticMesh(ObjectDataAsset->Mesh);*/
}

void UDisguiseManager::AddDisguisePoint(ANAPlayerController* NAPlayerController, AStudentCharacter* Student, UDisguiseDataAsset* DisguiseDataAsset)
{
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("AddDisguisePoint Function Called"));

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

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("AddDisguisePoint Function Succeed"));

	int32 Point = DisguisePointRow->Point;
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Point: ") + Point);

	NAPlayerState->SetDisguisePoint(DisguiseID, Point);
}
