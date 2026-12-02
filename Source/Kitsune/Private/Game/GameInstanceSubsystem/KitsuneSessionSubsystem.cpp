#include "Game/GameInstanceSubsystem/KitsuneSessionSubsystem.h"

#include "Game/GameInstanceSubsystem/KitsuneAuthSubsystem.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	FString GetErrorText(const FString& Reason)
	{
		if (Reason == TEXT("capacity_full"))
		{
			return TEXT("服务器已满，请稍后重试");
		}
		if (Reason == TEXT("account_banned"))
		{
			return TEXT("账号已被封禁");
		}
		return TEXT("网络异常，请稍后重试");
	}
}

void UKitsuneSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(
		this, &UKitsuneSessionSubsystem::ResetOnNewWorld);
}

void UKitsuneSessionSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	StopTicker();

	Super::Deinitialize();
}

bool UKitsuneSessionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	const UGameInstance* GI = Cast<UGameInstance>(Outer);
	return GI && !GI->IsDedicatedServerInstance(); /***  客户端专有   `BC@` ***/
}

UKitsuneSessionSubsystem* UKitsuneSessionSubsystem::Get(const UObject* WorldContextObject)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject))
	{
		return GI->GetSubsystem<UKitsuneSessionSubsystem>();
	}
	return nullptr;
}

void UKitsuneSessionSubsystem::EnterWorld()
{
	if (Phase != EPhase::Idle)
	{
		return;
	}
	ClearLastError();
	UKitsuneAuthSubsystem* Auth = UKitsuneAuthSubsystem::Get(this);
	if (!Auth || !Auth->IsLoggedIn())
	{
		Finish(false, TEXT("not_logged_in"));
		return;
	}

	Phase = EPhase::Entering;

	TWeakObjectPtr<UKitsuneSessionSubsystem> WeakThis(this);
	Auth->SendJsonRequest(TEXT("/instances/enter"), TEXT("POST"), TSharedPtr<FJsonObject>(),
	                      [WeakThis](const bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& Error)
	                      {
	                      		UKitsuneSessionSubsystem* Self = WeakThis.Get(); 
		                      if (!Self)
		                      {
			                      Self->Finish(false, TEXT("network_error"));
			                      return;
		                      }
		                      if (!bOk || !Json.IsValid())
		                      {
			                      Self->Finish(false, Error);
			                      return;
		                      }

		                      FString State;
		                      Json->TryGetStringField(TEXT("state"), State);
		                      if (State == TEXT("pending"))
		                      {
			                      if (!Json->TryGetStringField(TEXT("instance_id"), Self->InstanceID) || Self->InstanceID.IsEmpty())
			                      {
				                      Self->Finish(false, TEXT("bad_payload"));
				                      return;
			                      }

			                      Self->Phase = EPhase::Polling;
			                      Self->PollAttempts = 0;
			                      Self->bPollInFlight = false;
			                      Self->TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
				                      TEXT("KitsuneSession"), PollIntervalSec,
			                                                           [WeakThis](float)
			                                                           {
				                                                           if (UKitsuneSessionSubsystem* SessionSubsystem = WeakThis
					                                                           .Get())
				                                                           {
					                                                           SessionSubsystem->PollOnce();
				                                                           }
				                                                           return true;
			                                                           });
			                      return;
		                      }

		                      FString Address, Ticket;
		                      double PortValue = 0.0;
		                      Json->TryGetStringField(TEXT("address"), Address);
		                      Json->TryGetStringField(TEXT("ticket"), Ticket);
		                      Json->TryGetNumberField(TEXT("port"), PortValue);
		                      Self->TravelTo(Address, static_cast<int32>(PortValue), Ticket);
	                      });
}

void UKitsuneSessionSubsystem::Finish(const bool bOK, const FString& Reason)
{
	StopTicker();

	Phase = EPhase::Idle;
	bPollInFlight = false;
	LastError = bOK ? FString() : GetErrorText(Reason);

	if (!bOK)
	{
		UE_LOG(LogTemp, Warning, TEXT("[session] 进入失败：%s —— %s"), *Reason, *LastError);
	}

	OnEnterWorldResult.Broadcast(bOK, LastError);
}

void UKitsuneSessionSubsystem::PollOnce()
{
	if (Phase != EPhase::Polling || bPollInFlight)
	{
		return;
	}
	if (PollAttempts >= MaxPollAttempts)
	{
		Finish(false, TEXT("network_error"));
		return;
	}
	++PollAttempts;
	UKitsuneAuthSubsystem* Auth = UKitsuneAuthSubsystem::Get(this);
	if (!Auth)
	{
		Finish(false, TEXT("network_error"));
		return;
	}

	bPollInFlight = true;
	Auth->SendJsonRequest(FString::Printf(TEXT("/instances/%s"), *InstanceID), TEXT("GET"), nullptr,
	                      [WeakThis = TWeakObjectPtr<UKitsuneSessionSubsystem>(this)]
                      (const bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& Error)
	                      {
		                      UKitsuneSessionSubsystem* Self = WeakThis.Get();
	                      	if (!Self) return;
			Self->bPollInFlight = false;   
		                      if (!Self || Self->Phase != EPhase::Polling)
		                      {
			                      return;
		                      }
		                      if (!bOk || !Json.IsValid())
		                      {
			                      if (Error == TEXT("instance_dead") || Error == TEXT("instance_not_found"))
			                      {
				                      Self->Finish(false, Error);
			                      }
			                      return;
		                      }

		                      FString State;
		                      Json->TryGetStringField(TEXT("state"), State);
		                      if (State == TEXT("pending"))
		                      {
			                      return;
		                      }

		                      FString Address, Ticket;
		                      double Port = 0.0;
		                      Json->TryGetStringField(TEXT("address"), Address);
		                      Json->TryGetStringField(TEXT("ticket"), Ticket);
		                      Json->TryGetNumberField(TEXT("port"), Port);

		                      Self->TravelTo(Address, static_cast<int32>(Port), Ticket);
	                      });
}

void UKitsuneSessionSubsystem::StopTicker()
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
}

void UKitsuneSessionSubsystem::TravelTo(const FString& Address, const int32 Port, const FString& Ticket)
{
	StopTicker();
	APlayerController* PC = GetGameInstance() ? GetGameInstance()->GetFirstLocalPlayerController() : nullptr;
	if (!PC || Address.IsEmpty() || Port <= 0 || Ticket.IsEmpty())
	{
		Finish(false, TEXT("bad_ticket_payload"));
		return;
	}

	Phase = EPhase::Traveling;
	ClearLastError();

	UE_LOG(LogTemp, Log, TEXT("[session] ClientTravel %s:%d"), *Address, Port);
	PC->ClientTravel(FString::Printf(TEXT("%s:%d?ticket=%s"), *Address, Port, *Ticket),
	                 TRAVEL_Absolute);

	FTSTicker::GetCoreTicker().AddTicker(TEXT("KitsuneSession"), TravelTimeoutSec,
	                                     [WeakThis = TWeakObjectPtr<UKitsuneSessionSubsystem>(this)](float)
	                                     {
		                                     if (UKitsuneSessionSubsystem* Self = WeakThis.Get();
			                                     Self && Self->Phase == EPhase::Traveling)
		                                     {
			                                     Self->Finish(false, TEXT("network_error"));
		                                     }
		                                     return false;
	                                     });
}

void UKitsuneSessionSubsystem::ResetOnNewWorld(UWorld* LoadedWorld)
{
	if (Phase != EPhase::Traveling) return;

	StopTicker();
	Phase = EPhase::Idle;

	UE_LOG(LogTemp, Log, TEXT("[session] 换图完成: %s"),
	       LoadedWorld ? *LoadedWorld->GetName() : TEXT("null"));
}

void UKitsuneSessionSubsystem::NotifyServerRejected(const FString& Reason)
{
	Finish(false, Reason);
}
