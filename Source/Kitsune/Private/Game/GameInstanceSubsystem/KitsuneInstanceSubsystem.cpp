// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/GameInstanceSubsystem/KitsuneInstanceSubsystem.h"

#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"

UKitsuneInstanceSubsystem* UKitsuneInstanceSubsystem::Get(const UObject* WorldContextObject)
{
	const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject);
	return GI ? GI->GetSubsystem<UKitsuneInstanceSubsystem>() : nullptr;
}

void UKitsuneInstanceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

bool UKitsuneInstanceSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) return false;

	const UGameInstance* GI = Cast<UGameInstance>(Outer);
	return GI && IsRunningDedicatedServer();
}

void UKitsuneInstanceSubsystem::Deinitialize()
{
	if (HeartbeatHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(HeartbeatHandle);
		HeartbeatHandle.Reset();
	}
	
	Super::Deinitialize();
}

void UKitsuneInstanceSubsystem::RegisterToControlPlane()
{  
	if (State != EState::Idle)return;
	
	const UKitsuneServerSettings* S = GetDefault<UKitsuneServerSettings>();
	Port = ResolvePort();
    State = EState::Registering;

    const FString Body = FString::Printf(
        TEXT("{\"register_key\":\"%s\",\"port\":%d,\"capacity\":%d,\"map\":\"%s\"}"),
        *S->RegisterKey, Port, S->Capacity, *S->Map);

    const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
    Req->SetURL(S->ControlPlaneURL + TEXT("/instances/register"));
    Req->SetVerb(TEXT("POST"));
    Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Req->SetContentAsString(Body);

    Req->OnProcessRequestComplete().BindLambda(
        [WeakThis = TWeakObjectPtr<UKitsuneInstanceSubsystem>(this)]
        (FHttpRequestPtr, const FHttpResponsePtr& Res, const bool bOK)
        {
            UKitsuneInstanceSubsystem* Self = WeakThis.Get();
            if (!Self) return;

            if (!bOK || !Res.IsValid()) { Self->Fail(TEXT("connect_failed")); return; }

            if (const int32 Code = Res->GetResponseCode(); Code != 200 && Code != 409)
            {
                Self->Fail(FString::Printf(TEXT("register_http_%d"), Code));
                return;
            }

            TSharedPtr<FJsonObject> Json;
            const TSharedRef<TJsonReader<TCHAR>> Reader =
                TJsonReaderFactory<TCHAR>::Create(Res->GetContentAsString());
            if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
            {
                Self->Fail(TEXT("register_bad_json"));
                return;
            }

            Self->InstanceID = Json->GetStringField(TEXT("instance_id"));
            Self->SignKey    = Json->GetStringField(TEXT("sign_key"));

            if (double Ttl = Self->TicketTtl; Json->TryGetNumberField(TEXT("ticket_ttl"), Ttl)) Self->TicketTtl =
	            static_cast<int32>(Ttl);

            if (double Interval = Self->HeartbeatInterval; Json->TryGetNumberField(TEXT("heartbeat_interval"), Interval))
            {
                Self->HeartbeatInterval = static_cast<float>(Interval);
            }

            if (Self->InstanceID.IsEmpty() || Self->SignKey.IsEmpty())
            {
                Self->Fail(TEXT("register_missing_fields"));
                return;
            }

            Self->State = EState::Ready;
            // @BC 注册成功即算一次成功，给启动留一个完整窗口
            Self->LastHeartbeatOkTime = FPlatformTime::Seconds();
            UE_LOG(LogTemp, Log, TEXT("[instances] register ok %s port=%d"), *Self->InstanceID, Self->Port);

            Self->HeartbeatHandle = FTSTicker::GetCoreTicker().AddTicker(
                TEXT("KitsuneInstanceHeartbeat"), Self->HeartbeatInterval,
                [WeakThis](float)
                {
                    UKitsuneInstanceSubsystem* H = WeakThis.Get();
                    if (!H) return false;

                    // @BC 连续 3 个间隔没有任何一次成功（连不上 / 超时 / 非 200 都算失败）→ 主动退出。
                    // 用时间差而不是计数器：心跳异步，成功/失败回调可能乱序，计数会不准。
                    const double Elapsed = FPlatformTime::Seconds() - H->LastHeartbeatOkTime;
                    if (Elapsed > FMath::Max(H->HeartbeatInterval, 1.f) * 3.0)
                    {
                        H->Fail(TEXT("heartbeat_lost"));
                        return false;
                    }

                    H->SendHeartbeat();
                    return true; 
                });
        });

    Req->ProcessRequest();
}

void UKitsuneInstanceSubsystem::SendHeartbeat()
{ 
	if (State != EState::Ready) return;

	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const int32 Players = World ? World->GetNumPlayerControllers() : 0;

	const FString Body = FString::Printf(TEXT("{\"players\":%d,\"status\":\"ready\"}"), Players);
	const FString Url = GetDefault<UKitsuneServerSettings>()->ControlPlaneURL
		+ TEXT("/instances/") + InstanceID + TEXT("/heartbeat");

	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(Url);
	Req->SetVerb(TEXT("POST"));
	Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Req->SetContentAsString(Body);

	Req->OnProcessRequestComplete().BindLambda(
		[WeakThis = TWeakObjectPtr<UKitsuneInstanceSubsystem>(this)]
		(FHttpRequestPtr, const FHttpResponsePtr& Res, const bool bOK)
		{
			UKitsuneInstanceSubsystem* Self = WeakThis.Get();
			if (!Self) return;

			if (!bOK || !Res.IsValid())
			{
				UE_LOG(LogTemp, Warning, TEXT("[instances] 心跳没发出去"));
				return;
			}

			const int32 Code = Res->GetResponseCode();
			if (Code == 404)
			{
				Self->Fail(TEXT("heartbeat_404"));
				return;
			}
			if (Code != 200)
			{
				UE_LOG(LogTemp, Warning, TEXT("[instances] 心跳返回 %d"), Code);
				return;
			}

			// @BC 只有 200 才算心跳成功；失败不计数，由 ticker 判「多久没成功」
			Self->LastHeartbeatOkTime = FPlatformTime::Seconds();
		});

	Req->ProcessRequest();
}

void UKitsuneInstanceSubsystem::Fail(const FString& Reason)
{
	if (State == EState::Failed) return;
	State = EState::Failed;

	if (HeartbeatHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(HeartbeatHandle);
		HeartbeatHandle.Reset();
	}

	UE_LOG(LogTemp, Error, TEXT("[instances] %s —— 这台 DS 不能对外服务"), *Reason);

	if (IsRunningDedicatedServer())
	{
		FPlatformMisc::RequestExitWithStatus(false, 1);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[instances] 编辑器进程内不自动退出，请手动 Stop"));
	}
}

int32 UKitsuneInstanceSubsystem::ResolvePort()
{
	int32 Port = GetDefault<UKitsuneServerSettings>()->Port;
	FParse::Value(FCommandLine::Get(), TEXT("port="), Port);
	return Port;
}
