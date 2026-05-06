#pragma once
#include "CoreMinimal.h"
#include "BridgeDelegates.h"
#include "Http.h"

class MESHYBRIDGE_API FTripoSRHandler
{
public:
	void SetAPIKey(const FString& Key) { APIKey = Key; }

	void Generate(const FString& ImagePath, bool bRemoveBG, int32 MCRes,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);

	void Download(const FString& URL, const FString& SavePath,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed);

private:
	FString APIKey;
	static const FString QueueURL;
	static const FString StatusBase;

	void Submit(const FString& DataURI, bool bRemoveBG, int32 MCRes,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);
	void Poll(const FString& RequestId,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);

	void OnSubmitResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);
	void OnPollResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
		FString RequestId, FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);
	void OnDownloadResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
		FString SavePath, FOn3DComplete OnComplete, FOn3DFailed OnFailed);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> MakeReq(const FString& URL, const FString& Verb) const;
	FString ToBase64DataURI(const FString& FilePath) const;
};
