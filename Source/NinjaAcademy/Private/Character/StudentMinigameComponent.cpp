// Copyright OneBee Studios. All rights reserved.


#include "Character/StudentMinigameComponent.h"

#include "GameFramework/Character.h"

UStudentMinigameComponent::UStudentMinigameComponent()
{
}

void UStudentMinigameComponent::BeginPlay()
{
	Super::BeginPlay();

	// TODO: 학생 캐릭터로 교체
	OwnerCharacter = Cast<ACharacter>(GetOwner());
	OwnerController = OwnerCharacter ? OwnerCharacter->GetController() : nullptr;
}
