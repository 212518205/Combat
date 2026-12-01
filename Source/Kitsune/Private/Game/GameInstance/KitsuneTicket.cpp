#include "Game/GameInstance/KitsuneTicket.h"

#include "Kismet/GameplayStatics.h"

namespace 
{
	TSet<FString> GUsedJti;
}

FString FKitsuneTicket::ToBase64URL(const uint8* Data, const int32 Len)
{
	FString S = FBase64::Encode(Data, Len, EBase64Mode::UrlSafe);
	S.RemoveFromEnd(TEXT("="));
	return S;
}

bool FKitsuneTicket::FromBase64URL(const FString& Data, TArray<uint8>& OutBytes)
{
	return FBase64::Decode(Data, OutBytes, EBase64Mode::UrlSafe);
}

bool FKitsuneTicket::VerifyFromOptions(const FString& Options, const FString& SignKey, const FString& OwnInstanceID,
                                       FKitsuneTicketClaims& Claims, FString& OutError)
{
	const FString Ticket = UGameplayStatics::ParseOption(Options, TEXT("ticket"));
	if (Ticket.IsEmpty())
	{
		OutError = TEXT("missing_ticket");
		return false;
	}
	FString PayloadB64, MacB64;
	if (!Ticket.Split(TEXT("."), &PayloadB64, &MacB64))
	{
		OutError = TEXT("bad_ticket");
		return false;
	}
	const FTCHARToUTF8 KeyUTF8(SignKey);
	const FTCHARToUTF8 PayloadUTF8(PayloadB64);
	uint8 Mac[FSHA1::DigestSize];
	FSHA1::HMACBuffer(KeyUTF8.Get(), KeyUTF8.Length(), PayloadUTF8.Get(), PayloadUTF8.Length(), Mac);
	if (ToBase64URL(Mac, FSHA1::DigestSize) != MacB64)
	{
		OutError = TEXT("bad_signature");
		return false;
	}
	
	TArray<uint8> PayloadBytes;
	if (!FromBase64URL(PayloadB64, PayloadBytes) || PayloadBytes.Num() == 0)
	{
		OutError = TEXT("bad_payload");
		return false;
	}
	PayloadBytes.Add(0);
	const FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(PayloadBytes.GetData()), PayloadBytes.Num() - 1);
	
	TSharedPtr<FJsonObject> Json;
	if (const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<
			TCHAR>::Create(FString(Converter.Length(), Converter.Get())); !FJsonSerializer::Deserialize(Reader, Json) ||
		!
		Json.IsValid())
	{
		OutError = TEXT("bad_payload");
		return false;
	}
	
	int64 Sub = 0, Exp = 0;
	FString InstanceID, Role, Jti;
	Json->TryGetNumberField(TEXT("sub"), Sub);
	Json->TryGetNumberField(TEXT("exp"), Exp);
	Json->TryGetStringField(TEXT("inst"), InstanceID);
	Json->TryGetStringField(TEXT("role"), Role);
	Json->TryGetStringField(TEXT("jti"), Jti);
	
	if (InstanceID != OwnInstanceID){ OutError = TEXT("wrong_instance"); return false; };
	if (Exp < FDateTime::UtcNow().ToUnixTimestamp()){ OutError = TEXT("ticket_expired"); return false; }
	if (GUsedJti.Contains(Jti)){ OutError = TEXT("ticket_reused"); return false; }
	if (Sub <= 0 || Role.IsEmpty()){ OutError = TEXT("bad_payload"); return false; }
	
	GUsedJti.Add(Jti);
	
	Claims.bValid = true;
	Claims.AccountID = Sub;
	Claims.InstanceID = InstanceID;
	Claims.Role = Role;
	Claims.Jti = Jti;
	Claims.Exp = Exp;
	
	return true;
}
