// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Core/NAPlayerController.h"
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
}
