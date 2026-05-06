#pragma once
#include "CoreMinimal.h"
#include "BridgeDelegates.h"
#include "Http.h"

/**
 * Tripo3D REST API  (api.tripo3d.ai)
 * Free tier: daily generations, no credit card needed
 * Get key: https://platform.tripo3d.ai/api-keys
 */
class MESHYBRIDGE_API FTripo3DHandler
{
public:
	void SetAPIKey(const FString& Key) { APIKey = Key; }

	void Generate(const FString& ImagePath,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);

	void Download(const FString& URL, const FString& SavePath,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed);

private:
	FString APIKey;
	static const FString BaseURL;

	void UploadAndSubmit(const FString& ImagePath,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);
	void Poll(const FString& TaskId,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);

	void OnSubmitResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
		FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);
	void OnPollResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
		FString TaskId, FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress);
	void OnDownloadResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
		FString SavePath, FOn3DComplete OnComplete, FOn3DFailed OnFailed);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> MakeReq(const FString& URL, const FString& Verb) const;
	FString ToBase64DataURI(const FString& FilePath) const;
};
