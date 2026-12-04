#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KitsuneInstanceSubsystem.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Kitsune Server"))
class UKitsuneServerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere)
	FString ControlPlaneURL = TEXT("http://127.0.0.1:8080");
	
	UPROPERTY(Config, EditAnywhere)
	FString RegisterKey = TEXT("dev-register-key");
	
	UPROPERTY(Config, EditAnywhere)
	int32 Port = 7778;
	
	UPROPERTY(Config, EditAnywhere)
	int32 Capacity = 4;
	
	UPROPERTY(Config, EditAnywhere)
	FString Map = TEXT("TestPawn");
	
};

/**
 * 
 */
UCLASS()
class KITSUNE_API UKitsuneInstanceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	static UKitsuneInstanceSubsystem* Get(const UObject* WorldContextObject);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
	void RegisterToControlPlane();
	
	bool IsReady() const { return State == EState::Ready; }
	FString GetSignKey() const { return SignKey; }
	FString GetInstanceID() const { return InstanceID; }
	
protected:
	void SendHeartbeat();
	void Fail(const FString& Reason);
	static int32 ResolvePort();
	
	enum class EState { Idle, Registering, Ready, Failed,};
	
	EState  State = EState::Idle;
	FString InstanceID;
	FString SignKey;
	int32   Port = 0;
	int32   TicketTtl = 300;
	float   HeartbeatInterval = 5.f;
	// @BC 最后一次心跳成功的时间（FPlatformTime::Seconds）。判「连续失败」用时间差，
	// 不用计数器：请求是异步的，成功/失败回调可能乱序，计数会错。
	double  LastHeartbeatOkTime = 0.0;
	FTSTicker::FDelegateHandle HeartbeatHandle;
};
