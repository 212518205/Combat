#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KitsuneSessionSubsystem.generated.h"

UENUM(BlueprintType)
enum class EPhase : uint8
{
	Idle,
	Entering,
	Polling,
	Traveling
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnterWorldResultDelegate, const bool, bOk, const FString&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSessionPhaseChangedDelegate, EPhase, Phase);

/**
 * 
 */
UCLASS()
class KITSUNE_API UKitsuneSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	static UKitsuneSessionSubsystem* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable)
	void EnterWorld();

	void NotifyServerRejected(const FString& Reason);

	UFUNCTION(BlueprintCallable)
	void ClearLastError() { LastError.Empty(); }

	UFUNCTION(BlueprintCallable)
	const FString& GetLastError() const { return LastError; }

	UFUNCTION(BlueprintPure, Category="Kitsune|Session")
	bool IsBusy() const { return Phase != EPhase::Idle; }

	UPROPERTY(BlueprintAssignable)
	FOnEnterWorldResultDelegate OnEnterWorldResult;
	
	UPROPERTY(BlueprintAssignable)
	FOnSessionPhaseChangedDelegate OnSessionPhaseChanged;

protected:
	void SetPhase(const EPhase& InPhase);
	void Finish(const bool bOK, const FString& Reason);
	void PollOnce();
	void StopTicker();
	void TravelTo(const FString& Address, int32 Port, const FString& Ticket);
	void ResetOnNewWorld(UWorld* LoadedWorld);

	EPhase Phase = EPhase::Idle;
	FString LastError;
	FString InstanceID;
	int32 PollAttempts = 0;
	bool bPollInFlight = false;
	FTSTicker::FDelegateHandle TickerHandle;

	static constexpr float PollIntervalSec = 1.f;
	static constexpr int32 MaxPollAttempts = 20;
	static constexpr float TravelTimeoutSec = 10.f;
};
