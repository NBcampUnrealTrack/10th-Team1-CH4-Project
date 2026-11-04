// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

#include "Character/StudentCharacter.h"
#include "Core/NAPlayerController.h"
#include "Kismet/KismetSystemLibrary.h"

void UDisguiseManager::Disguise(APlayerController* InPlayerController, AActor* TargetActor)
{
	UKismetSystemLibrary::PrintString(this, FString(TEXT("Entered Disguise")));
	ANAPlayerController* PlayerController = Cast<ANAPlayerController>(InPlayerController);
	if (!IsValid(PlayerController))
	{
		return;
	}

	AStudentCharacter* Student = PlayerController->GetStudentPawn();
	if (!IsValid(Student))
	{
		return;
	}

	FVector Location = PlayerController->GetPawn()->GetActorLocation();
	FRotator Rotation = PlayerController->GetControlRotation();

	AActor* Actor = GetWorld()->SpawnActor<AActor>(TargetActor->StaticClass(), Location, Rotation);
	if (!IsValid(Actor))
	{
		return;
	}

	ACharacter* NewPawn = Cast<ACharacter>(Actor);

	PlayerController->SetPawn(NewPawn);
	PlayerController->SetInputMappingContext();

	Student->DisablePawn();
}

void UDisguiseManager::Undisguise(APlayerController* InPlayerController)
{
	ANAPlayerController* PlayerController = Cast<ANAPlayerController>(InPlayerController);
	if (!IsValid(PlayerController))
	{
		return;
	}

	AStudentCharacter* Student = PlayerController->GetStudentPawn();
	if (!IsValid(Student))
	{
		return;
	}

	FVector Location = PlayerController->GetPawn()->GetActorLocation();
	FRotator Rotation = PlayerController->GetControlRotation();

	PlayerController->GetPawn()->Destroy();
	PlayerController->SetPawn(Student);
	PlayerController->SetInputMappingContext();

	Student->TeleportTo(Location, Rotation);
	Student->EnablePawn();
}
