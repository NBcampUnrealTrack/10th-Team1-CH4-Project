// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoleSelectDetector.generated.h"

class UBoxComponent;
class ANAPlayerCharacter;

// 로비용: 플레이어가 이 상자에 들어오면 CharacterClass(교수 또는 학생) 캐릭터로 바꿔서 빙의시킴
UCLASS()
class NINJAACADEMY_API ARoleSelectDetector : public AActor
{
	GENERATED_BODY()

public:
	ARoleSelectDetector();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnDetectorBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 지금 캐릭터를 없애고 같은 자리에 CharacterClass 캐릭터를 만들어 빙의 (서버에서만)
	void ChangeCharacter(ANAPlayerCharacter* OldCharacter);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Box")
	TObjectPtr<UBoxComponent> BoxComponent;

	// 들어오면 바뀔 캐릭터 (BP_Professor / BP_Student 등)
	UPROPERTY(EditAnywhere, Category = "Role")
	TSubclassOf<ANAPlayerCharacter> CharacterClass;
};
