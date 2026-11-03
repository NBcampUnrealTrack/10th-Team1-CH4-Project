// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/PlayerController.h"

#include "NAPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class AStudentCharacter;

UCLASS()
class NINJAACADEMY_API ANAPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANAPlayerController();

protected:
	virtual void BeginPlay() override;

public:
	void SetInputMappingContext();

	FORCEINLINE AStudentCharacter* GetStudentPawn() { return StudentPawn; };

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;

private:
	AStudentCharacter* StudentPawn;
};
