#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KitsuneAuthSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAuthResultDelegate, bool, bSuccess, int64, AccountID, const FString&, ErrorMessage);

class FJsonObject;

/**
 * 
 */
UCLASS()
class KITSUNE_API UKitsuneAuthSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
	static UKitsuneAuthSubsystem* Get(const UObject* WorldContextObject);
	void ValidateToken(const FString& InToken, TFunction<void(bool bOK, int64 AccountID)> OnDone);
	
	UFUNCTION(BlueprintCallable)
	void Register(const FString& InEmail, const FString& InPassword, const FString& InDisplayName);
	
	UFUNCTION(BlueprintCallable)
	void Login(const FString& InEmail, const FString& InPassword);
	
	UFUNCTION(BlueprintCallable)
	void TryAutoLogin();
	
	UFUNCTION(BlueprintCallable)
	void Logout();
	
	UFUNCTION(BlueprintPure)
	bool IsLoggedIn() const { return AccountID > 0 && !AccessToken.IsEmpty(); }
	const FString& GetAccessToken() const { return AccessToken; }
	int64 GetAccountID() const { return AccountID; }
	
	void SendJsonRequest(
		const FString& Path,
		const FString& Verb,
		const TSharedPtr<FJsonObject>&
		Body, TFunction<void(bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& Error)>OnDone, const FString&
		OverrideToken = FString());
	
	UPROPERTY(BlueprintAssignable)
	FOnAuthResultDelegate OnAuthResult;
	
private:
	void RequestProfile();
	void SaveSession() const;
	bool LoadSession();
	void ClearSession();
	
	FString BaseURL = TEXT("http://192.168.2.101:8080");
	FString AccessToken;
	FString RefreshToken;
	FString DisplayName;
	int64 AccountID = 0;
	
	TArray<TSharedPtr<class IHttpRequest, ESPMode::ThreadSafe>> PendingRequests;
};
