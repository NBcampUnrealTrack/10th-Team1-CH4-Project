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
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/* Owning Client */
public:
	// 변신 키 입력. 변신 중이면 서버에 변신 해제를 요청하고, 아니면 변신 미니게임을 요청한다.
	void HandleDisguiseInput();

	// 바라보고 있는 변신 대상으로 변신 미니게임을 서버에 요청한다. 로비도 같은 경로를 쓰며, 로비에서는 쿨타임과 미니게임 제한시간이 없다.
	// 쿨타임과 변신할 자리는 여기서 먼저 확인하지만, 최종 판정은 서버가 한다.
	void TryToDisguise();

	/* Server */
public:
	// 서버가 판정한 미니게임 결과(Partial/Success)로 변신을 적용하고 점수를 더한다.
	// 변신하지 못했으면(변신 대상이 사라짐 등) false 반환
	bool ApplyDisguise(AActor* DisguiseTargetActor, EMiniGameResult MiniGameResult);

	// 학생 모습으로 되돌린다.
	void Undisguise();

	// 변신 형태를 바꾼다. 서버에서만 호출한다. (조종하는 클라이언트에는 복제되어 HUD와 동물 입력 매핑이 갱신됨)
	void SetPlayerForm(EPlayerFormType NewForm);

	/* Common */
public:
	EPlayerFormType GetPlayerForm() const { return PlayerForm; }

	// 변신 형태가 바뀌면 이 기기에서 호출된다. (서버, 소유 클라이언트 포함 모든 기기)
	FOnPlayerFormChanged OnPlayerFormChanged;

	FORCEINLINE UDataTable* GetDisguiseDataTable() const { return DisguiseDataTable; };
	FORCEINLINE USkeletalMesh* GetDefaultSkeletalMesh() const { return DefaultSkeletalMesh; };
	FORCEINLINE TSubclassOf<UAnimInstance> GetDefaultAnimClass() const { return DefaultAnimClass; };
	FORCEINLINE float GetDefaultCapsuleHeight() const { return DefaultCapsuleHeight; };
	FORCEINLINE float GetDefaultCapsuleRadius() const { return DefaultCapsuleRadius; };
	FORCEINLINE AActor* GetTargetActor() const { return TargetActor; };

protected:
	// 클라이언트가 변신 해제를 요청한다. 서버는 변신 중일 때만 해제한다.
	UFUNCTION(Server, Reliable)
	void ServerRequestUndisguise();

	UFUNCTION()
	void OnRep_PlayerForm(EPlayerFormType OldForm);

private:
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

	// 변신 형태가 바뀐 뒤 이 기기에서 처리할 일: 이벤트 알림, 조종하는 로컬 플레이어의 동물 입력 매핑 추가/제거
	void HandlePlayerFormChanged(EPlayerFormType OldForm);

protected:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UDisguiseManager> DisguiseManager;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DisguiseComponent|DataTable")
	UDataTable* DisguiseDataTable;

private:
	TObjectPtr<USkeletalMesh> DefaultSkeletalMesh;
	TSubclassOf<UAnimInstance> DefaultAnimClass;
	float DefaultCapsuleHeight;
	float DefaultCapsuleRadius;

	// 조종하는 클라이언트가 마지막으로 미니게임을 요청한 변신 대상. 서버는 미니게임 세션에 기억한 대상을 쓴다.
	AActor* TargetActor;

	// 지금 변신 형태. 서버가 정하고 모든 기기에 복제된다.
	UPROPERTY(ReplicatedUsing = OnRep_PlayerForm)
	EPlayerFormType PlayerForm = EPlayerFormType::Student;
};
