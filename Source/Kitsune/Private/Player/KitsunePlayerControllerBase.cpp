#include "Player/KitsunePlayerControllerBase.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Characters/KitsuneCharacter.h"
#include "Game/KitsunePlayerState.h"
#include "Game/GameInstanceSubsystem/KitsuneAuthSubsystem.h"
#include "Game/GameInstanceSubsystem/KitsuneSessionSubsystem.h"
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

void AKitsunePlayerControllerBase::ClientReturnToMainMenuWithTextReason_Implementation(const FText& Reason)
{
	if (UKitsuneSessionSubsystem* S = UKitsuneSessionSubsystem::Get(this))
	{
		S->NotifyServerRejected(Reason.ToString());   // missing_ticket / bad_signature / ...
	}
	Super::ClientReturnToMainMenuWithTextReason_Implementation(Reason);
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


void AKitsunePlayerControllerBase::Server_Authenticate_Implementation(const FString& InAccessToken)
{
	UKitsuneAuthSubsystem* Auth = UKitsuneAuthSubsystem::Get(this);
	if (!Auth)return;
	
	TWeakObjectPtr<AKitsunePlayerControllerBase> WeakThis(this);
	Auth->ValidateToken(InAccessToken, 
		[WeakThis](const bool bOK, const int64 AccountID)
		{
			const AKitsunePlayerControllerBase* Self = WeakThis.Get();
			if (!Self)return;
			
			if (!bOK || AccountID <= 0)
			{
				UE_LOG(LogTemp, Warning, TEXT("Auth %s 校验失败Authenticate"), *Self->GetName());
				return;
			}
			
			AKitsunePlayerState* PS = Self->GetPlayerState<AKitsunePlayerState>();
			if (!PS)
			{
				UE_LOG(LogTemp, Warning, TEXT("Auth 校验成功但获取PlayerState失败"));
				return;
			}
			
			PS->SetPlayerUID(AccountID);
			UE_LOG(LogTemp, Log, TEXT("[Auth] %s 认证成功 uid=%lld"), *Self->GetName(), AccountID);
		});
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
	
	if (!IsLocalController())return;
	if (GetNetMode() == NM_Standalone)return;
	
	UKitsuneAuthSubsystem* Auth = UKitsuneAuthSubsystem::Get(this);
	if (!Auth || !Auth->IsLoggedIn())
	{
		UE_LOG(LogTemp, Warning, TEXT("Auth 本地未登录， 跳过 PlayerUID 写入"));
		return;
	}
	
	if (HasAuthority())
	{
		/***  专门针对监听服务器模式测试用   `BC@` ***/
		TWeakObjectPtr<AKitsunePlayerControllerBase> WeakThis(this);
		GetWorldTimerManager().SetTimerForNextTick(
			[WeakThis]()
			{
				AKitsunePlayerControllerBase* Self = WeakThis.Get();
				if (!Self)return;
				UKitsuneAuthSubsystem* LocalAuth = UKitsuneAuthSubsystem::Get(Self);
				AKitsunePlayerState* PS = Self->GetPlayerState<AKitsunePlayerState>();
				if (!LocalAuth || !PS)return;
				
				PS->SetPlayerUID(LocalAuth->GetAccountID());
			});
	}
	else
	{
		Server_Authenticate(Auth->GetAccessToken());
	}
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

