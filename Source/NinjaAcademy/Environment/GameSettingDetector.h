// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameSettingDetector.generated.h"

class UBoxComponent;
class UNAUIManagerSubsystem;

// 로비용: 들어가면 게임 설정 UI를 띄움 (방장 = 수정 가능, 클라이언트 = 보기만)
// UI는 각자 자기 화면에만 띄우는 것이라 서버를 거치지 않음
UCLASS()
class NINJAACADEMY_API AGameSettingDetector : public AActor
{
	GENERATED_BODY()

public:
	AGameSettingDetector();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnDetectorBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDetectorEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 이 컴퓨터에서 조종하는 내 캐릭터면 그 UIManager, 아니면 nullptr
	UNAUIManagerSubsystem* GetLocalUIManager(AActor* Other) const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Box")
	TObjectPtr<UBoxComponent> BoxComponent;
};
