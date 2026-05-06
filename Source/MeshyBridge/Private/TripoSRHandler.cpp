#include "TripoSRHandler.h"
#include "BridgeUtil.h"

const FString FTripoSRHandler::QueueURL   = TEXT("https://queue.fal.run/fal-ai/triposr");
const FString FTripoSRHandler::StatusBase = TEXT("https://queue.fal.run/fal-ai/triposr/requests/");

TSharedRef<IHttpRequest, ESPMode::ThreadSafe> FTripoSRHandler::MakeReq(
	const FString& URL, const FString& Verb) const
{
	return BridgeUtil::MakeRequest(URL, Verb,
		TEXT("Authorization"), FString::Printf(TEXT("Key %s"), *APIKey));
}

FString FTripoSRHandler::ToBase64DataURI(const FString& FilePath) const
{
	return BridgeUtil::FileToBase64DataURI(FilePath);
}

void FTripoSRHandler::Generate(const FString& ImagePath, bool bRemoveBG, int32 MCRes,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (APIKey.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("fal.ai API key is empty.")); return; }
	FString DataURI = ToBase64DataURI(ImagePath);
	if (DataURI.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("Failed to read image file.")); return; }

	OnProgress.ExecuteIfBound(TEXT("[TripoSR] Submitting job..."), 8);
	Submit(DataURI, bRemoveBG, MCRes, OnComplete, OnFailed, OnProgress);
}

void FTripoSRHandler::Submit(const FString& DataURI, bool bRemoveBG, int32 MCRes,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	TSharedPtr<FJsonObject> Body = MakeShareable(new FJsonObject());
	Body->SetStringField(TEXT("image_url"),             DataURI);
	Body->SetBoolField  (TEXT("do_remove_background"),  bRemoveBG);
	Body->SetNumberField(TEXT("mc_resolution"),         (double)MCRes);
	Body->SetStringField(TEXT("output_format"),         TEXT("glb"));
	Body->SetNumberField(TEXT("foreground_ratio"),      0.9);

	FString Json;
	TSharedRef<TJsonWriter<>> W = TJsonWriterFactory<>::Create(&Json);
	FJsonSerializer::Serialize(Body.ToSharedRef(), W);

	auto Req = MakeReq(QueueURL, TEXT("POST"));
	Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Req->SetContentAsString(Json);
	Req->OnProcessRequestComplete().BindRaw(this, &FTripoSRHandler::OnSubmitResponse,
		OnComplete, OnFailed, OnProgress);
	Req->ProcessRequest();
}

void FTripoSRHandler::OnSubmitResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (!bOK || !Res.IsValid())
	{ OnFailed.ExecuteIfBound(TEXT("[TripoSR] Network error.")); return; }

	int32 Code = Res->GetResponseCode();
	if (Code == 403)
	{ OnFailed.ExecuteIfBound(TEXT("[TripoSR] 403 - Balance exhausted. Top up at fal.ai/dashboard/billing")); return; }
	if (Code != 200 && Code != 201 && Code != 202)
	{ OnFailed.ExecuteIfBound(FString::Printf(TEXT("[TripoSR] Error %d: %s"), Code, *Res->GetContentAsString())); return; }

	auto Json = BridgeUtil::ParseJSON(Res->GetContentAsString());
	if (!Json.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[TripoSR] Failed to parse response.")); return; }

	FString ReqId = Json->GetStringField(TEXT("request_id"));
	if (ReqId.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("[TripoSR] No request_id in response.")); return; }

	OnProgress.ExecuteIfBound(TEXT("[TripoSR] Job queued, generating..."), 20);
	Poll(ReqId, OnComplete, OnFailed, OnProgress);
}

void FTripoSRHandler::Poll(const FString& RequestId,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	auto Req = MakeReq(StatusBase + RequestId, TEXT("GET"));
	Req->OnProcessRequestComplete().BindRaw(this, &FTripoSRHandler::OnPollResponse,
		RequestId, OnComplete, OnFailed, OnProgress);
	Req->ProcessRequest();
}

void FTripoSRHandler::OnPollResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FString RequestId, FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (!bOK || !Res.IsValid())
	{ FPlatformProcess::Sleep(3.f); Poll(RequestId, OnComplete, OnFailed, OnProgress); return; }

	auto Json = BridgeUtil::ParseJSON(Res->GetContentAsString());
	if (!Json.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[TripoSR] Failed to parse status.")); return; }

	FString Status = Json->GetStringField(TEXT("status"));

	if (Status == TEXT("COMPLETED"))
	{
		FString GlbURL;
		TSharedPtr<FJsonObject> Output = Json->GetObjectField(TEXT("output"));
		if (Output.IsValid())
		{
			TSharedPtr<FJsonObject> Mesh = Output->GetObjectField(TEXT("model_mesh"));
			if (Mesh.IsValid()) GlbURL = Mesh->GetStringField(TEXT("url"));
			if (GlbURL.IsEmpty()) GlbURL = Output->GetStringField(TEXT("url"));
		}
		if (GlbURL.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("[TripoSR] No GLB URL in output.")); return; }
		OnProgress.ExecuteIfBound(TEXT("[TripoSR] Done! Downloading..."), 92);
		OnComplete.ExecuteIfBound(GlbURL);
	}
	else if (Status == TEXT("FAILED"))
	{ OnFailed.ExecuteIfBound(TEXT("[TripoSR] Generation failed.")); }
	else
	{
		int32 QPos = 0; Json->TryGetNumberField(TEXT("queue_position"), QPos);
		int32 Prog  = FMath::Clamp(20 + (10 - FMath::Min(QPos, 10)) * 5, 20, 85);
		OnProgress.ExecuteIfBound(FString::Printf(TEXT("[TripoSR] %s (queue: %d)"), *Status, QPos), Prog);
		FPlatformProcess::Sleep(3.f);
		Poll(RequestId, OnComplete, OnFailed, OnProgress);
	}
}

void FTripoSRHandler::Download(const FString& URL, const FString& SavePath,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed)
{
	auto Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(URL); Req->SetVerb(TEXT("GET"));
	Req->OnProcessRequestComplete().BindRaw(this, &FTripoSRHandler::OnDownloadResponse,
		SavePath, OnComplete, OnFailed);
	Req->ProcessRequest();
}

void FTripoSRHandler::OnDownloadResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FString SavePath, FOn3DComplete OnComplete, FOn3DFailed OnFailed)
{
	if (!bOK || !Res.IsValid() || Res->GetResponseCode() != 200)
	{ OnFailed.ExecuteIfBound(TEXT("[TripoSR] Download failed.")); return; }
	if (!BridgeUtil::SaveResponse(Res, SavePath))
	{ OnFailed.ExecuteIfBound(FString::Printf(TEXT("[TripoSR] Cannot save: %s"), *SavePath)); return; }
	OnComplete.ExecuteIfBound(SavePath);
}
