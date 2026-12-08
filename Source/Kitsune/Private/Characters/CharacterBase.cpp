

#include "Characters/CharacterBase.h"
#include "MotionWarpingComponent.h"
#include "Component/UI/KitsuneWidgetComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "UI/Widget/Components/CharacterWidget/CharacterWidgetBase.h"

// Sets default values
ACharacterBase::ACharacterBase()
{
 	PrimaryActorTick.bCanEverTick = false;

	MotionWarpingComp = CreateDefaultSubobject<UMotionWarpingComponent>("MotionWarpingComponent");
	
	LockMarkerComp = CreateDefaultSubobject<UKitsuneWidgetComponent>(TEXT("LockMarkerComp"));
	LockMarkerComp->SetupAttachment(GetMesh(), LockMarkerSocketName);
	LockMarkerComp->SetWidgetSpace(EWidgetSpace::Screen);
	LockMarkerComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	DamagePopupComp = CreateDefaultSubobject<UKitsuneWidgetComponent>(TEXT("DamagePopupComponent"));
	DamagePopupComp->SetupAttachment(GetRootComponent());
	DamagePopupComp->SetWidgetSpace(EWidgetSpace::Screen);
	DamagePopupComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	CharacterStateComp = CreateDefaultSubobject<UKitsuneWidgetComponent>(TEXT("CharacterStateComponent"));
	CharacterStateComp->SetupAttachment(GetRootComponent());
	CharacterStateComp->SetWidgetSpace(EWidgetSpace::Screen);
	CharacterStateComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	LockMarkerComp->SetVisibility(false);
}

UAbilitySystemComponent* ACharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComp;
}

void ACharacterBase::UpdateLockMarkerVisible(const bool bVisible)
{
	if (LockMarkerComp)
	{
		LockMarkerComp->SetVisibility(bVisible);
	}
}

FGenericTeamId ACharacterBase::GetGenericTeamId() const
{
	return ActorTeamID;
}

UAttributeSet* ACharacterBase::GetAttributeSet() const
{
	return AttributeSet;
}

void ACharacterBase::SetCharacterProperties(const FCharacterProperties& CharacterProperties)
{
	UCharacterMovementComponent* MovementComp = GetCharacterMovement();
	if (!MovementComp)
	{
		return;
	}

	// 三个开关互斥：PhysicsRotation 里 bOrientRotationToMovement 优先且会静默屏蔽
	// bUseControllerDesiredRotation，所以先全部关掉，再按枚举打开唯一的那一个。
	MovementComp->bOrientRotationToMovement = false;
	MovementComp->bUseControllerDesiredRotation = false;
	bUseControllerRotationYaw = false;

	switch (CharacterProperties.RotationMode)
	{
	case EKitsuneRotationMode::OrientToMovement:
		MovementComp->bOrientRotationToMovement = true;
		break;

	case EKitsuneRotationMode::OrientToController:
		// PhysicsRotation 读 Controller->GetDesiredRotation()，需要 Controller 存在
		MovementComp->bUseControllerDesiredRotation = true;
		break;

	case EKitsuneRotationMode::OrientToControllerHard:
		// 走 APawn::FaceRotation，把 Yaw 瞬时对齐控制朝向
		bUseControllerRotationYaw = true;
		break;
	}

	MovementComp->MaxWalkSpeed = CharacterProperties.MaxWalkSpeed;
	MovementComp->RotationRate = FRotator(0.f, CharacterProperties.RotationRateYaw, 0.f);
}

void ACharacterBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME_CONDITION_NOTIFY(ACharacterBase, ActorTeamID, COND_None, REPNOTIFY_Always);
}

void ACharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ACharacterBase::BeginPlay()
{
	Super::BeginPlay();
}

void ACharacterBase::InitAbilityInfo()
{
	
}
