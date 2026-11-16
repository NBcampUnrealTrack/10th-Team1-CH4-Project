// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "AI/NAAnimalBase.h"
#include "Components/ActorComponent.h"
#include "Data/Enum/PlayerFormType.h"

#include "DisguiseComponent.generated.h"

class UDisguiseManager;
class ANAPlayerController;
class UInteractionComponent;
class UStudentMinigameComponent;
class USkeletalMesh;
class UAnimInstance;
enum class EMiniGameResult : uint8;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnPlayerFormChanged, EPlayerFormType);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent), Blueprintable)
class NINJAACADEMY_API UDisguiseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDisguiseComponent();

protected:
	virtual void BeginPlay() override;

public:
	void HandleDisguiseInput();

	// 바라보고 있는 변신 대상으로 변신 미니게임을 시작한다. 로비도 같은 경로를 쓰며, 로비에서는 쿨타임과 미니게임 제한시간이 없다.
	void TryToDisguise();

	// 미니게임 결과(Partial/Success)에 따라 변신 점수가 달라진다. 로비에서는 쿨타임이 없고, 변신하면 준비 상태가 된다.
	void Disguise(EMiniGameResult MiniGameResult);
	void Undisguise();

	EPlayerFormType GetPlayerForm() const { return PlayerForm; }
	void SetPlayerForm(EPlayerFormType NewForm);
	FOnPlayerFormChanged OnPlayerFormChanged;

	FORCEINLINE UDataTable* GetDisguiseDataTable() const { return DisguiseDataTable; };
	FORCEINLINE USkeletalMesh* GetDefaultSkeletalMesh() const { return DefaultSkeletalMesh; };
	FORCEINLINE TSubclassOf<UAnimInstance> GetDefaultAnimClass() const { return DefaultAnimClass; };
	FORCEINLINE float GetDefaultCapsuleHeight() const { return DefaultCapsuleHeight; };
	FORCEINLINE float GetDefaultCapsuleRadius() const { return DefaultCapsuleRadius; };
	FORCEINLINE AActor* GetTargetActor() const { return TargetActor; };

private:
	void ResetDisguiseCooldown();

	/**
	 * 컨트롤러는 캐싱하지 않고 사용할 때마다 얻는다. BeginPlay 시점에는 아직 빙의 전일 수 있고,
	 * 탈락 등으로 빙의가 풀리면 캐싱한 값이 오래된 값이 되기 때문이다.
	 * @return 오너 캐릭터를 지금 조종하는 컨트롤러. 조종하는 컨트롤러가 없으면 nullptr.
	 */
	ANAPlayerController* GetOwnerController() const;

	/**
	 * 오너 캐릭터가 가진 컴포넌트는 복사해 두지 않고, 필요할 때 오너의 getter로 가져온다.
	 * @return 오너가 학생 캐릭터가 아니면 nullptr.
	 */
	UInteractionComponent* GetOwnerInteractionComponent() const;
	UStudentMinigameComponent* GetOwnerMinigameComponent() const;

	// 지금 게임 단계가 로비인지 여부.
	bool IsInLobby() const;

protected:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UDisguiseManager> DisguiseManager;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|Value")
	float DisguiseCooldown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|DataTable")
	UDataTable* DisguiseDataTable;

private:
	TObjectPtr<USkeletalMesh> DefaultSkeletalMesh;
	TSubclassOf<UAnimInstance> DefaultAnimClass;
	float DefaultCapsuleHeight;
	float DefaultCapsuleRadius;

	AActor* TargetActor;

	bool bCanDisguise;
	EPlayerFormType PlayerForm = EPlayerFormType::Student;

	FTimerHandle DisguiseTimer;
};
