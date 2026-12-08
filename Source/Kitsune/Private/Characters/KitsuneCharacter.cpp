
#include "Characters/KitsuneCharacter.h"

#include "Characters/Data/DataAssetStartDataBase.h"
#include "Component/Combat/PlayerCombatComponent.h"
#include"GameFramework/CharacterMovementComponent.h"
#include "Component/Interaction/InteractionComponent.h"
#include "Components/BoxComponent.h"
#include "Inventory/InventoryComponent.h"
#include"Game/KitsunePlayerState.h"
#include "Game/GameInstanceSubsystem/KitsuneSaveSubsystem.h"
#include "AbilitySystem/KitsuneAbilitySystemComponent.h"
#include "UI/ViewModel/ViewModelWorldSubsystem.h" 

AKitsuneCharacter::AKitsuneCharacter()
{
	bReplicateUsingRegisteredSubObjectList = true;
	
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 400.f, 0.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	CombatComponent = CreateDefaultSubobject<UPlayerCombatComponent>(TEXT("CombatComponent"));
	InteractComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractComponent"));
	InventoryComp = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
	
	DetectionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DetectionBox"));
	DetectionBox->SetupAttachment(GetRootComponent());
	DetectionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectionBox->SetCollisionObjectType(ECC_WorldDynamic);
	DetectionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectionBox->SetCollisionResponseToChannel(ECC_GameTraceChannel13, ECR_Overlap);
	DetectionBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnDetectionBoxBeginOverlap);
	DetectionBox->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnDetectionBoxEndOverlap);
	
}

void AKitsuneCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	InitAbilityInfo();
	if (AKitsunePlayerState* PS = Cast<AKitsunePlayerState>(GetPlayerState()))
	{
		PS->OnPlayerUIDChanged.RemoveAll(this);
		PS->OnPlayerUIDChanged.AddUObject(this, &ThisClass::HandlePlayerUIDChanged);
		HandlePlayerUIDChanged(PS->GetPlayerUID());
	}
}

void AKitsuneCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	InitAbilityInfo();
}

UKitsuneCombatComponent* AKitsuneCharacter::GetKitsuneCombatComponent() const
{
	return CombatComponent;
}

UInteractionComponent* AKitsuneCharacter::GetInteractionComp()
{
	return InteractComponent;
}

void AKitsuneCharacter::HandlePlayerUIDChanged(const int64 InUID) const
{
	if (!HasAuthority())return;

	const AKitsunePlayerState* PS = Cast<AKitsunePlayerState>(GetPlayerState());
	const int64 ValidValue = InUID > 0 ? InUID : PS ? PS->GetPlayerUID() : 0;
	if (!PS || ValidValue <= 0)return;
	
	if (UKitsuneSaveSubsystem* Subsystem = UKitsuneSaveSubsystem::GetSaveSubsystem(this))
	{
		for (UActorComponent* SavableComp : GetComponentsByInterface(USavableInterface::StaticClass()))
		{
			Subsystem->RegisterForSaving(ValidValue, SavableComp);
		}
		Subsystem->EnsureLoadedForPlayer(InUID);
	}
	
}

void AKitsuneCharacter::InitAbilityInfo()
{
	Super::InitAbilityInfo();

	AKitsunePlayerState* KitsunePlayerState = GetPlayerState<AKitsunePlayerState>();
	check(KitsunePlayerState);
	AbilitySystemComp = KitsunePlayerState->GetAbilitySystemComponent();
	AbilitySystemComp->InitAbilityActorInfo(KitsunePlayerState, this);

	AttributeSet = KitsunePlayerState->GetAttributeSet();

	// 移动参数不是复制属性，两端必须各自应用，否则客户端会一直用构造函数里的默认值，
	// 与服务端的移动模型不一致（朝向、侧移、闪避方向全部跟着错）
	if (InitialInfoData)
	{
		SetCharacterProperties(InitialInfoData->CharacterProperties);
	}

	if (HasAuthority())
	{
		if (InitialInfoData && GetAbilitySystemComponent())
		{
			InitialInfoData->InitAbilityAndEffectToASC(GetAbilitySystemComponent(), CharacterLevel);
		}
		ActorTeamID = FGenericTeamId(static_cast<uint8>(EKitsuneTeamID::TeamA));
	}

	if (UViewModelWorldSubsystem* VMReg = UViewModelWorldSubsystem::Get(this))
	{
		VMReg->NotifyHostDataSourceReady(this); 
	}

}

void AKitsuneCharacter::OnDetectionBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor)return;
	/*** TODO: 可选，检查OtherActor是否是可锁定的目标，目前靠ECC_GameTraceChannel13检查，即为Enemy通道... [2026年8月27日 0:25:58 来自`@BC@`] ***/
	
	if (UPlayerCombatComponent* Combat = FindComponentByClass<UPlayerCombatComponent>())
	{
		Combat->LockedTargetInto(OtherActor);
	}
}

void AKitsuneCharacter::OnDetectionBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!OtherActor)return;
	
	if (UPlayerCombatComponent* Combat = FindComponentByClass<UPlayerCombatComponent>())
	{
		Combat->LockedTargetLeave(OtherActor);
	}
}

