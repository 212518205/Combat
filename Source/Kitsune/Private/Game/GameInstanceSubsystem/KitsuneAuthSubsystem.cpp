#include "Game/GameInstanceSubsystem/KitsuneAuthSubsystem.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	FString GetSessionFileName()
	{
		return UE::GetPlayInEditorID() >= 0
			? FString::Printf(TEXT("Auth/Session_%d.json"), UE::GetPlayInEditorID())
			: TEXT("Auth/Session.json");
	}
}

void UKitsuneAuthSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadSession();
}

void UKitsuneAuthSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

bool UKitsuneAuthSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) return false;
	return !IsRunningDedicatedServer();
}

UKitsuneAuthSubsystem* UKitsuneAuthSubsystem::Get(const UObject* WorldContextObject)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject))
	{
		return GI->GetSubsystem<UKitsuneAuthSubsystem>();   
	}
	return nullptr;
}

void UKitsuneAuthSubsystem::ValidateToken(const FString& InToken, TFunction<void(bool bOK, int64 AccountID)> OnDone)
{
	if (InToken.IsEmpty())
	{
		if (OnDone)
		{
			OnDone(false, 0);
		}
		return;
	}
	
	SendJsonRequest(TEXT("/me"), TEXT("GET"), nullptr,
		[OnDone](const bool bOK, const TSharedPtr<FJsonObject>& Json, const FString& Error)
	{
			double IDValid = 0.0;
		const bool bInvalid = bOK && Json.IsValid() && Json->TryGetNumberField(TEXT("account_id"), IDValid) && IDValid > 0.0; 
			if (OnDone)
			{
				OnDone(bOK, bInvalid ? static_cast<int64>(IDValid) : 0.0);
			}
	}, InToken);
}

void UKitsuneAuthSubsystem::Register(const FString& InEmail, const FString& InPassword, const FString& InDisplayName)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("email"), InEmail);
	Body->SetStringField(TEXT("password"), InPassword);
	Body->SetStringField(TEXT("display_name"), InDisplayName);

	SendJsonRequest(TEXT("/auth/register"), TEXT("POST"), Body,
	                [this, InEmail, InPassword](const bool bOK, const TSharedPtr<FJsonObject>& Json, const FString& Error)
	                {
		                if (bOK)
		                {
			                Login(InEmail, InPassword);
		                }
		                else
		                {
			                OnAuthResult.Broadcast(false, 0, Error);
		                }
	                }  );
}

void UKitsuneAuthSubsystem::Login(const FString& InEmail, const FString& InPassword)
{
	const TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("email"), InEmail);
	Body->SetStringField(TEXT("password"), InPassword);

	SendJsonRequest(TEXT("/auth/login"), TEXT("POST"), Body,
	                [this](const bool bOk, const TSharedPtr<FJsonObject>& Json,
	                       const FString& Error)
	                {
		                if (!bOk || !Json.IsValid())
		                {
			                OnAuthResult.Broadcast(false, 0, Error);
			                return;
		                }

		                Json->TryGetStringField(TEXT("access_token"), AccessToken);
		                Json->TryGetStringField(TEXT("refresh_token"), RefreshToken);
		                Json->TryGetStringField(TEXT("display_name"), DisplayName);

		                double IDValue = 0.0;
		                if (!Json->TryGetNumberField(TEXT("account_id"), IDValue) || IDValue <= 0.0)
		                {
			                OnAuthResult.Broadcast(false, 0, TEXT("bad_login_payload"));
			                return;
		                }

		                AccountID = static_cast<int64>(IDValue);
		                SaveSession();
		                OnAuthResult.Broadcast(true, AccountID, FString());
	                }  );
}

void UKitsuneAuthSubsystem::TryAutoLogin()
{
	if (RefreshToken.IsEmpty())
	{
		OnAuthResult.Broadcast(false, 0, TEXT("no_session"));
		return;
	}
	
	const TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("refresh_token"), RefreshToken);

	SendJsonRequest(TEXT("/auth/refresh"), TEXT("POST"), Body,
	                [this](const bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& Error)
	                {
		                if (!bOk || !Json.IsValid())
		                {
			                OnAuthResult.Broadcast(false, 0, Error);
			                return;
		                }
		                FString NewAccessToken;
		                if (!Json->TryGetStringField(TEXT("access_token"), NewAccessToken) ||
			                NewAccessToken.IsEmpty())
		                {
			                ClearSession();
			                OnAuthResult.Broadcast(false, 0, TEXT("bad_refresh_payload"));
			                return;
		                }
	                	
		                AccessToken = NewAccessToken;
		                RequestProfile();
	                });
}

void UKitsuneAuthSubsystem::Logout()
{
	if (!RefreshToken.IsEmpty())
	{
		const TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetStringField(TEXT("refresh_token"), RefreshToken);
		SendJsonRequest(TEXT("/auth/logout"), TEXT("POST"), Body, nullptr  );
	}
	ClearSession();
	OnAuthResult.Broadcast(false, 0, TEXT("logged_out"));
}

void UKitsuneAuthSubsystem::SendJsonRequest(const FString& Path, const FString& Verb,
                                            const TSharedPtr<FJsonObject>& Body, TFunction<void(
	                                            bool bOk, const TSharedPtr<FJsonObject>& Json,
	                                            const FString& Error)> OnDone, const FString& OverrideToken)
{
	FString BodyString;
	if (Body.IsValid())
	{
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyString);
		FJsonSerializer::Serialize(Body.ToSharedRef(), Writer);
	}
	const TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BaseURL + Path);
	Request->SetVerb(Verb);
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	if (const FString TokenToSend = OverrideToken.IsEmpty() ? AccessToken : OverrideToken; !TokenToSend.IsEmpty())
	{
		Request->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *TokenToSend));
	}
	Request->SetContentAsString(BodyString);
	Request->SetTimeout(10.f);

	PendingRequests.Add(Request);
	
	auto Complete = [OnDone](const bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& Error)
	{
		if (OnDone)
		{
			OnDone(bOk, Json, Error);
		}	
	};

	Request->OnProcessRequestComplete().BindLambda(
		[this, Request, Complete](FHttpRequestPtr, const FHttpResponsePtr& Response, const bool bConnected)
		{
			PendingRequests.Remove(Request);

			if (!bConnected || !Response.IsValid())
			{
				Complete(false, nullptr, TEXT("network_error"));
				return;
			}

			const int32 Code = Response->GetResponseCode();
			const FString Content = Response->GetContentAsString();
			TSharedPtr<FJsonObject> Json;
			if (const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Content); !
				FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
			{
				Complete(false, nullptr, FString::Printf(TEXT("bad_json_%d"), Code));
				return;
			}

			if (Code < 200 || Code >= 300)
			{
				FString Err;
				Json->TryGetStringField(TEXT("error"), Err);
				Complete(false, nullptr, Err.IsEmpty() ? FString::Printf(TEXT("http_%d"), Code) : Err);
				return;
			}

			Complete(true, Json, FString());
		});
	Request->ProcessRequest();
}

void UKitsuneAuthSubsystem::RequestProfile()
{
	SendJsonRequest(TEXT("/me"), TEXT("GET"), nullptr, 
	                [this](const bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& Error)
	                {
		                if (!bOk || !Json.IsValid())
		                {
			                ClearSession();
			                OnAuthResult.Broadcast(false, 0, Error);
			                return;
		                }
		                double NewAccountID = 0.0;
		                if (!Json->TryGetNumberField(TEXT("account_id"), NewAccountID) || NewAccountID <= 0.0)
		                {
			                ClearSession();
			                OnAuthResult.Broadcast(false, 0, TEXT("bad_profile_payload"));
			                return;
		                }
		
		                AccountID = static_cast<int64>(NewAccountID);
		                Json->TryGetStringField(TEXT("display_name"), DisplayName);
		
		                SaveSession();
		                OnAuthResult.Broadcast(true, AccountID, FString());
	                });
}

void UKitsuneAuthSubsystem::SaveSession() const
{
	const FString FilePath = FPaths::Combine(FPaths::ProjectSavedDir(), GetSessionFileName());
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);

	const TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
	Obj->SetStringField(TEXT("access_token"), AccessToken);
	Obj->SetStringField(TEXT("refresh_token"), RefreshToken);
	Obj->SetStringField(TEXT("display_name"), DisplayName);
	Obj->SetNumberField(TEXT("account_id"), static_cast<double>(AccountID));

	FString Raw;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Raw);
	FJsonSerializer::Serialize(Obj, Writer);


	FFileHelper::SaveStringToFile(Raw, *FilePath);
}

bool UKitsuneAuthSubsystem::LoadSession()
{
	const FString FilePath = FPaths::Combine(FPaths::ProjectSavedDir(), GetSessionFileName());

	FString Raw;
	if (!FFileHelper::LoadFileToString(Raw, *FilePath))
	{
		return false;
	}
	
	TSharedPtr<FJsonObject> Json;
	if (const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw); !
		FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Auth] session.json 解析失败，按未登录处理"));
		return false;
	}
	
	Json->TryGetStringField(TEXT("access_token"), AccessToken);
	Json->TryGetStringField(TEXT("refresh_token"), RefreshToken);
	Json->TryGetStringField(TEXT("display_name"), DisplayName);

	if (double IDValue = 0.0; Json->TryGetNumberField(TEXT("account_id"), IDValue))
	{
		AccountID = static_cast<int64>(IDValue);
	}
	
	return !RefreshToken.IsEmpty();
}

void UKitsuneAuthSubsystem::ClearSession()
{
	AccountID = 0;
	AccessToken.Reset();
	RefreshToken.Reset();
	DisplayName.Reset();

	const FString FilePath = FPaths::Combine(FPaths::ProjectSavedDir(), GetSessionFileName());
	IFileManager::Get().Delete(*FilePath, false, true, true);
}
