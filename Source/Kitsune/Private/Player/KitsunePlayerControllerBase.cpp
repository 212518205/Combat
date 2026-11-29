#include "Player/KitsunePlayerControllerBase.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Characters/KitsuneCharacter.h"
#include "GameFramework/GameModeBase.h"
#include "Input/KitsuneInputConfig.h"
#include "UserSettings/EnhancedInputUserSettings.h"

static FString BuildTravelURL(const FString& LevelName,
							  const TSubclassOf<AGameModeBase> GameModeClass,
							  const bool bSeamless,
							  const bool bListen)
{
	TArray<FString> Options;
	if (GameModeClass) Options.Add(FString::Printf(TEXT("game=%s"), *GameModeClass->GetPathName()));
	if (bSeamless)     Options.Add(TEXT("SeamlessTravel"));
	if (bListen)       Options.Add(TEXT("listen"));    

	return Options.IsEmpty()
		? LevelName
		: FString::Printf(TEXT("%s?%s"), *LevelName, *FString::Join(Options, TEXT("?")));
}


void AKitsunePlayerControllerBase::OnRep_Pawn()
{
	Super::OnRep_Pawn();

	OnControlledPawnChanged();
}

void AKitsunePlayerControllerBase::TravelToLevel_Implementation(const FString& LevelName,
	TSubclassOf<AGameModeBase> GameModeClass, const bool bSeamless, const bool bListen)
{
	UWorld* World = GetWorld();
	if (!World || LevelName.IsEmpty())return;
	const FString TravelURL = BuildTravelURL(LevelName, GameModeClass, bSeamless, bListen);

	// [KS-EDIT] bAbsolute 必须为 false，否则会丢掉当前 Host/Port，切图后 NetDriver 起不来
	World->ServerTravel(TravelURL, false);

	// [KS-EDIT] ServerTravel 默认把切换倒计时设为 ServerTravelPause（4 秒），压到 1 秒
	World->NextSwitchCountdown = FMath::Min(World->NextSwitchCountdown, 1.0f);
}


void AKitsunePlayerControllerBase::OnControlledPawnChanged()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
		GetLocalPlayer());
	if (!Subsystem)return;

	UKitsuneInputConfig* KitsuneInputConfig = GetInputConfig();
	if (!KitsuneInputConfig)return;

	if (const bool bIsApplyInput = KitsuneInputConfig && ShouldApplyInputForPawn(GetPawn()); !bIsApplyInput)
	{
		for (const FKitsuneInputMapping& MappingContext : KitsuneInputConfig->InputMappings)
		{
			if (const UInputMappingContext* IMC = MappingContext.IMC.Get())
			{
				Subsystem->RemoveMappingContext(IMC);
			}
		}
		return;
	}
	for (const auto& [IMC, Priority, bRegisterWithSettings] : KitsuneInputConfig->InputMappings)
	{
		if (!IMC)continue;
		if (bRegisterWithSettings)
		{
			if (UEnhancedInputUserSettings* Settings = Subsystem->GetUserSettings())
			{
				Settings->RegisterInputMappingContext(IMC.Get());
			}
		}
		Subsystem->AddMappingContext(IMC.Get(), Priority);
	}
}

bool AKitsunePlayerControllerBase::ShouldApplyInputForPawn(const APawn* InPawn)
{
	return InPawn && InPawn->Implements<UPawnInteractInterface>();
}

void AKitsunePlayerControllerBase::BeginPlay()
{
	Super::BeginPlay();
	
}

void AKitsunePlayerControllerBase::SetupInputComponent()
{
	Super::SetupInputComponent();
}

void AKitsunePlayerControllerBase::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	OnControlledPawnChanged();
}

void AKitsunePlayerControllerBase::OnUnPossess()
{
	Super::OnUnPossess();

	OnControlledPawnChanged();
}

