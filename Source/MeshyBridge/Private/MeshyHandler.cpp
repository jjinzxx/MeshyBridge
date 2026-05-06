#include "MeshyHandler.h"
#include "BridgeUtil.h"

const FString FMeshyHandler::BaseURL = TEXT("https://api.meshy.ai");

TSharedRef<IHttpRequest, ESPMode::ThreadSafe> FMeshyHandler::MakeReq(
	const FString& URL, const FString& Verb) const
{
	return BridgeUtil::MakeRequest(URL, Verb,
		TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *APIKey));
}

FString FMeshyHandler::ToBase64DataURI(const FString& FilePath) const
{
	return BridgeUtil::FileToBase64DataURI(FilePath);
}

void FMeshyHandler::Generate(const FString& ImagePath,
	const FString& ArtStyle, const FString& NegPrompt,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (APIKey.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("Meshy API key is empty.")); return; }

	FString DataURI = ToBase64DataURI(ImagePath);
	if (DataURI.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("[Meshy] Cannot read image.")); return; }

	TSharedPtr<FJsonObject> Body = MakeShareable(new FJsonObject());
	Body->SetStringField(TEXT("image_url"),  DataURI);
	Body->SetStringField(TEXT("art_style"),  ArtStyle);
	if (!NegPrompt.IsEmpty())
		Body->SetStringField(TEXT("negative_prompt"), NegPrompt);

	TArray<TSharedPtr<FJsonValue>> Fmts;
	Fmts.Add(MakeShareable(new FJsonValueString(TEXT("glb"))));
	Body->SetArrayField(TEXT("target_formats"), Fmts);

	FString Json;
	TSharedRef<TJsonWriter<>> W = TJsonWriterFactory<>::Create(&Json);
	FJsonSerializer::Serialize(Body.ToSharedRef(), W);

	auto Req = MakeReq(BaseURL + TEXT("/v2/image-to-3d"), TEXT("POST"));
	Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Req->SetContentAsString(Json);
	Req->OnProcessRequestComplete().BindRaw(this, &FMeshyHandler::OnSubmitResponse,
		OnComplete, OnFailed, OnProgress);

	OnProgress.ExecuteIfBound(TEXT("[Meshy] Uploading to Meshy AI..."), 8);
	Req->ProcessRequest();
}

void FMeshyHandler::OnSubmitResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (!bOK || !Res.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[Meshy] Network error.")); return; }

	int32 Code = Res->GetResponseCode();
	if (Code != 200 && Code != 202)
	{ OnFailed.ExecuteIfBound(FString::Printf(TEXT("[Meshy] Error %d: %s"), Code, *Res->GetContentAsString())); return; }

	auto Json = BridgeUtil::ParseJSON(Res->GetContentAsString());
	if (!Json.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[Meshy] Parse error.")); return; }

	FString TaskId = Json->GetStringField(TEXT("result"));
	if (TaskId.IsEmpty()) TaskId = Json->GetStringField(TEXT("id"));
	if (TaskId.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("[Meshy] No task ID returned.")); return; }

	OnProgress.ExecuteIfBound(TEXT("[Meshy] Task created, generating 3D..."), 18);
	Poll(TaskId, OnComplete, OnFailed, OnProgress);
}

void FMeshyHandler::Poll(const FString& TaskId,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	auto Req = MakeReq(BaseURL + TEXT("/v2/image-to-3d/") + TaskId, TEXT("GET"));
	Req->OnProcessRequestComplete().BindRaw(this, &FMeshyHandler::OnPollResponse,
		TaskId, OnComplete, OnFailed, OnProgress);
	Req->ProcessRequest();
}

void FMeshyHandler::OnPollResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FString TaskId, FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (!bOK || !Res.IsValid())
	{ FPlatformProcess::Sleep(3.f); Poll(TaskId, OnComplete, OnFailed, OnProgress); return; }

	auto Json = BridgeUtil::ParseJSON(Res->GetContentAsString());
	if (!Json.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[Meshy] Poll parse error.")); return; }

	FString Status = Json->GetStringField(TEXT("status"));
	int32   Prog   = (int32)Json->GetNumberField(TEXT("progress"));

	OnProgress.ExecuteIfBound(FString::Printf(TEXT("[Meshy] %s"), *Status),
		FMath::Clamp(Prog, 18, 88));

	if (Status == TEXT("SUCCEEDED"))
	{
		FString GlbURL;
		TSharedPtr<FJsonObject> URLs = Json->GetObjectField(TEXT("model_urls"));
		if (URLs.IsValid()) GlbURL = URLs->GetStringField(TEXT("glb"));
		if (GlbURL.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("[Meshy] No GLB URL.")); return; }
		OnProgress.ExecuteIfBound(TEXT("[Meshy] Done! Downloading..."), 92);
		OnComplete.ExecuteIfBound(GlbURL);
	}
	else if (Status == TEXT("FAILED") || Status == TEXT("EXPIRED"))
	{ OnFailed.ExecuteIfBound(FString::Printf(TEXT("[Meshy] Task %s."), *Status)); }
	else
	{ FPlatformProcess::Sleep(3.f); Poll(TaskId, OnComplete, OnFailed, OnProgress); }
}

void FMeshyHandler::Download(const FString& URL, const FString& SavePath,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed)
{
	auto Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(URL); Req->SetVerb(TEXT("GET"));
	Req->OnProcessRequestComplete().BindRaw(this, &FMeshyHandler::OnDownloadResponse,
		SavePath, OnComplete, OnFailed);
	Req->ProcessRequest();
}

void FMeshyHandler::OnDownloadResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FString SavePath, FOn3DComplete OnComplete, FOn3DFailed OnFailed)
{
	if (!bOK || !Res.IsValid() || Res->GetResponseCode() != 200)
	{ OnFailed.ExecuteIfBound(TEXT("[Meshy] Download failed.")); return; }
	if (!BridgeUtil::SaveResponse(Res, SavePath))
	{ OnFailed.ExecuteIfBound(FString::Printf(TEXT("[Meshy] Cannot save: %s"), *SavePath)); return; }
	OnComplete.ExecuteIfBound(SavePath);
}
