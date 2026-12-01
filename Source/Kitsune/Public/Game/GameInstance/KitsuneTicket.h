#pragma once

#include "CoreMinimal.h"

struct FKitsuneTicketClaims
{
	bool bValid = false;
	int64 AccountID = 0;
	FString InstanceID;
	FString Role;
	int64 Exp = 0;
	FString Jti;
};

namespace FKitsuneTicket
{
	FString ToBase64URL(const uint8* Data, int32 Len);
	bool FromBase64URL(const FString& Data, TArray<uint8>& OutBytes);
	bool VerifyFromOptions(
		const FString& Options,
		const FString& SignKey,
		const FString& OwnInstanceID,
		FKitsuneTicketClaims& Claims,
		FString& OutError);
}
