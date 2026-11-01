// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StudentMinigameComponent.generated.h"

// TODO: 프로토타이밍 끝나면 Blueprintable 제거 및 BlueprintImplementableEvent 제거하고 C++에서 구현하도록 변경
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable )
class NINJAACADEMY_API UStudentMinigameComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStudentMinigameComponent();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintImplementableEvent)
	void ConvertInputToMiniGame();

	UFUNCTION(BlueprintImplementableEvent)
	void ConvertInputToMainGame();

protected:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AController> OwnerController;
};
