// Copyright OneBee Studios. All rights reserved.

#include "Manager/DisguiseManager.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalHiComponent.h"
#include "AI/NAAnimalBase.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/MiniGameResult.h"
#include "Data/Struct/DisguiseStruct.h"
#include "Disguise/DataAsset/DisguiseAnimalDataAsset.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "Disguise/DataAsset/DisguiseObjectDataAsset.h"
#include "Disguise/DataAsset/DisguisePointRow.h"
#include "Disguise/NADisguiseObject.h"
#include "Kismet/KismetSystemLibrary.h"

bool UDisguiseManager::Disguise(AStudentCharacter* Student, AActor* TargetActor, EMiniGameResult MiniGameResult)
{
	// 변신은 서버만 적용한다. 외형, 위치, 점수는 복제로 클라이언트에 반영된다.
	if (!IsValid(Student) || Student->HasAuthority() == false || !IsValid(TargetActor))
	{
		return false;
	}

	UDisguiseAnimalDataAsset* AnimalDataAsset = nullptr;
	UDisguiseObjectDataAsset* ObjectDataAsset = nullptr;
	if (const ANAAnimalBase* Animal = Cast<ANAAnimalBase>(TargetActor))
	{
		AnimalDataAsset = Cast<UDisguiseAnimalDataAsset>(Animal->GetDisguiseDataAsset_Implementation());
	}
	else if (const ANADisguiseObject* Object = Cast<ANADisguiseObject>(TargetActor))
	{
		ObjectDataAsset = Cast<UDisguiseObjectDataAsset>(Object->GetDisguiseDataAsset_Implementation());
	}

	if (!IsValid(AnimalDataAsset) && !IsValid(ObjectDataAsset))
	{
		return false;
	}

	// 변신 후 모습이 주변과 겹치지 않는 가장 가까운 자리/회전으로 옮김 (지금 자리가 괜찮으면 그대로)
	// 미니게임 동안 주변이 바뀌어 자리가 없어졌으면 그냥 지금 자리에서 변신
	FVector DisguiseLocation;
	FRotator DisguiseRotation;
	if (TargetActor->Implements<UDisguisableInterface>() && IDisguisableInterface::Execute_CanDisguise(TargetActor, Student, DisguiseLocation, DisguiseRotation))
	{
		Student->MoveToDisguiseLocation(DisguiseLocation, DisguiseRotation);
	}

	// mesh, anim instance 변경 (동물 입력 매핑은 PlayerForm이 복제되면 조종하는 클라이언트가 추가한다)
	if (IsValid(AnimalDataAsset))
	{
		ToAnimal(Student, AnimalDataAsset);
		AddDisguisePoint(Student, AnimalDataAsset, MiniGameResult);
	}
	else
	{
		ToObject(Student, ObjectDataAsset, MiniGameResult);
		AddDisguisePoint(Student, ObjectDataAsset, MiniGameResult);
	}

	return true;
}

void UDisguiseManager::Undisguise(AStudentCharacter* Student)
{
	// 변신 해제도 서버만 적용한다.
	if (!IsValid(Student) || Student->HasAuthority() == false)
	{
		return;
	}

	UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent();
	if (!IsValid(DisguiseComponent))
	{
		return;
	}

	ToAnimal(
		Student,
		DisguiseComponent->GetDefaultSkeletalMesh(),
		DisguiseComponent->GetDefaultAnimClass(),
		DisguiseComponent->GetDefaultCapsuleHeight(),
		DisguiseComponent->GetDefaultCapsuleRadius(),
		nullptr,
		nullptr,
		nullptr);

	Student->ResetPlayerSpeed();

	DisguiseComponent->SetPlayerForm(EPlayerFormType::Student);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, USkeletalMesh* SkeletalMesh, UClass* AnimInstance, float CollisionHeight, float CollisionRadius, UAnimMontage* CryMontage, UAnimMontage* HiMontage, USoundBase* CrySound)
{
	FAnimalDisguiseData AnimalDisguiseData{};
	AnimalDisguiseData.SkeletalMesh = SkeletalMesh;
	AnimalDisguiseData.SkeletalMeshLocation = FVector(0.f, 0.f, -CollisionHeight);
	AnimalDisguiseData.CollisionHeight = CollisionHeight;
	AnimalDisguiseData.CollisionRadius = CollisionRadius;
	AnimalDisguiseData.AnimClass = AnimInstance;

	FObjectDisguiseData ObjectDisguiseData{};
	ObjectDisguiseData.StaticMesh = nullptr;

	Student->SetPlayerAnimalDisguiseData(AnimalDisguiseData);
	Student->SetPlayerSkeletalMeshVisibility(true);
	Student->SetPlayerAnimalComponent(CryMontage, HiMontage, CrySound);
	Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);

	FVector NicknameLocation = FVector(0.f, 0.f, CollisionHeight);
	Student->SetNicknameLocation(NicknameLocation);
}

void UDisguiseManager::ToAnimal(AStudentCharacter* Student, UDisguiseAnimalDataAsset* AnimalDataAsset)
{
	ToAnimal(Student, AnimalDataAsset->Mesh, AnimalDataAsset->AnimClass, AnimalDataAsset->CollisionHeight, AnimalDataAsset->CollisionRadius, AnimalDataAsset->CryMontage, AnimalDataAsset->HiMontage, AnimalDataAsset->CrySound);

	Student->SetPlayerWalkSpeed(AnimalDataAsset->WalkSpeed);
	Student->SetPlayerRunSpeed(AnimalDataAsset->RunSpeed);

	if (UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent())
	{
		DisguiseComponent->SetPlayerForm(EPlayerFormType::Animal);
	}
}

void UDisguiseManager::ToObject(AStudentCharacter* Student, UDisguiseObjectDataAsset* ObjectDataAsset, EMiniGameResult MiniGameResult)
{
	UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent();
	if (!IsValid(DisguiseComponent))
	{
		return;
	}

	FObjectDisguiseData ObjectDisguiseData{};
	ObjectDisguiseData.StaticMesh = MiniGameResult == EMiniGameResult::Partial && IsValid(ObjectDataAsset->PartialMesh)
										? ObjectDataAsset->PartialMesh
										: ObjectDataAsset->Mesh;
	ObjectDisguiseData.StaticMeshHeight = ObjectDataAsset->MeshHeight;

	Student->SetPlayerSkeletalMeshVisibility(false);
	Student->SetPlayerObjectDisguiseData(ObjectDisguiseData);

	// 물체 모습에서도 이동 충돌(벽, 바닥)은 캡슐이 맡는다. 캡슐이 메시보다 굵으면 창처럼 가는 물체가 벽에 붙지 못하고 떠 있으므로,
	// 메시의 가로 폭(피벗에서 가장 먼 X/Y 거리)에 맞춰 줄인다. 원래 반지름보다 키우지는 않는다. (큰 물체는 지금처럼)
	if (IsValid(ObjectDisguiseData.StaticMesh))
	{
		const FBox MeshBox = ObjectDisguiseData.StaticMesh->GetBoundingBox();
		const float MeshRadius = FMath::Max(
			FMath::Max(FMath::Abs(MeshBox.Min.X), FMath::Abs(MeshBox.Max.X)),
			FMath::Max(FMath::Abs(MeshBox.Min.Y), FMath::Abs(MeshBox.Max.Y)));

		constexpr float MinObjectCapsuleRadius = 5.f;
		const float MaxRadius = FMath::Min(DisguiseComponent->GetDefaultCapsuleRadius(), Student->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
		Student->SetPlayerCapsuleRadius(FMath::Clamp(MeshRadius, MinObjectCapsuleRadius, MaxRadius));
	}

	Student->SetPlayerWalkSpeed(ObjectDataAsset->WalkSpeed);
	Student->SetPlayerRunSpeed(ObjectDataAsset->RunSpeed);

	// FVector NicknameLocation = FVector(0.f, 0.f, ObjectDataAsset->MeshHeight);
	FVector NicknameLocation = Student->GetDisguiseStaticMeshComponent()->GetRelativeLocation();
	NicknameLocation.Z += ObjectDataAsset->MeshHeight;
	Student->SetNicknameLocation(NicknameLocation);

	DisguiseComponent->SetPlayerForm(EPlayerFormType::Object);
}

void UDisguiseManager::AddDisguisePoint(AStudentCharacter* Student, UDisguiseDataAsset* DisguiseDataAsset, EMiniGameResult MiniGameResult)
{
	// 점수는 서버만 계산한다.
	if (!IsValid(Student) || Student->HasAuthority() == false || !IsValid(DisguiseDataAsset))
	{
		return;
	}

	// 게임 진행(Play) 중에만 점수/기록. 준비 시간에 변신한 건 기록도 안 남겨서 게임 시작 후 같은 대상으로 다시 점수 받을 수 있게
	const ANAGameState* NAGameState = Student->GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState) || NAGameState->GetGamePhase() != EGamePhase::Play)
	{
		return;
	}

	ANAPlayerState* NAPlayerState = Student->GetPlayerState<ANAPlayerState>();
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

	// 미니게임 결과에 따라 획득 점수를 정한다. Success는 전부, Partial은 절반(정수 나눗셈의 몫).
	int32 EarnedPoint = 0;
	switch (MiniGameResult)
	{
	case EMiniGameResult::Success:
		EarnedPoint = DisguisePointRow->Point;
		break;
	case EMiniGameResult::Partial:
		EarnedPoint = DisguisePointRow->Point / 2;
		break;
	default:
		break;
	}

	// 0점이면 기록하지 않는다. 기록하면 변신 목록에서 완료한 대상으로 표시된다.
	if (EarnedPoint > 0)
	{
		NAPlayerState->SetDisguisePoint(DisguiseID, EarnedPoint);
	}
}
