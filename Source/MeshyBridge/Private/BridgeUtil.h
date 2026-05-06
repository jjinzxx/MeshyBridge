#pragma once
#include "CoreMinimal.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Misc/FileHelper.h"
#include "Misc/Base64.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// Shared inline helpers — included by each handler .cpp
namespace BridgeUtil
{
	inline TSharedRef<IHttpRequest, ESPMode::ThreadSafe> MakeRequest(
		const FString& URL, const FString& Verb,
		const FString& AuthHeader, const FString& AuthValue)
	{
		auto Req = FHttpModule::Get().CreateRequest();
		Req->SetURL(URL);
		Req->SetVerb(Verb);
		Req->SetHeader(AuthHeader, AuthValue);
		Req->SetHeader(TEXT("Accept"), TEXT("application/json"));
		return Req;
	}

	inline FString FileToBase64DataURI(const FString& FilePath)
	{
		TArray<uint8> Data;
		if (!FFileHelper::LoadFileToArray(Data, *FilePath)) return FString();
		FString Ext  = FPaths::GetExtension(FilePath).ToLower();
		FString Mime = (Ext == TEXT("png")) ? TEXT("image/png") : TEXT("image/jpeg");
		return FString::Printf(TEXT("data:%s;base64,%s"), *Mime, *FBase64::Encode(Data));
	}

	inline bool SaveResponse(FHttpResponsePtr Res, const FString& SavePath)
	{
		return FFileHelper::SaveArrayToFile(Res->GetContent(), *SavePath);
	}

	inline TSharedPtr<FJsonObject> ParseJSON(const FString& Str)
	{
		TSharedPtr<FJsonObject> Out;
		TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Str);
		FJsonSerializer::Deserialize(R, Out);
		return Out;
	}
}
