#include "Tripo3DHandler.h"
#include "BridgeUtil.h"
#include "Containers/Ticker.h"

const FString FTripo3DHandler::BaseURL = TEXT("https://api.tripo3d.ai/v2/openapi");

TSharedRef<IHttpRequest, ESPMode::ThreadSafe> FTripo3DHandler::MakeReq(
	const FString& URL, const FString& Verb) const
{
	return BridgeUtil::MakeRequest(URL, Verb,
		TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *APIKey));
}

FString FTripo3DHandler::ToBase64DataURI(const FString& FilePath) const
{
	return BridgeUtil::FileToBase64DataURI(FilePath);
}

void FTripo3DHandler::Generate(const FString& ImagePath,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (APIKey.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("Tripo3D API key is empty.")); return; }
	OnProgress.ExecuteIfBound(TEXT("[Tripo3D] Uploading image..."), 8);
	UploadAndSubmit(ImagePath, OnComplete, OnFailed, OnProgress);
}

void FTripo3DHandler::UploadAndSubmit(const FString& ImagePath,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	// Tripo3D image-to-3D: POST /task with type=image_to_model + file upload
	// Upload image as multipart form
	FString Boundary = TEXT("----UnrealBridge") + FString::FromInt(FMath::Rand());

	TArray<uint8> ImageData;
	if (!FFileHelper::LoadFileToArray(ImageData, *ImagePath))
	{ OnFailed.ExecuteIfBound(TEXT("[Tripo3D] Cannot read image file.")); return; }

	FString Ext      = FPaths::GetExtension(ImagePath).ToLower();
	FString MimeType = (Ext == TEXT("png")) ? TEXT("image/png") : TEXT("image/jpeg");
	FString FileName = FPaths::GetCleanFilename(ImagePath);

	// Build multipart body
	TArray<uint8> Body;
	auto AppendStr = [&](const FString& S)
	{
		auto Bytes = StringCast<ANSICHAR>(*S);
		Body.Append((const uint8*)Bytes.Get(), Bytes.Length());
	};

	// Part 1: file
	AppendStr(FString::Printf(TEXT("--%s\r\n"), *Boundary));
	AppendStr(FString::Printf(
		TEXT("Content-Disposition: form-data; name=\"file\"; filename=\"%s\"\r\n"), *FileName));
	AppendStr(FString::Printf(TEXT("Content-Type: %s\r\n\r\n"), *MimeType));
	Body.Append(ImageData);
	AppendStr(TEXT("\r\n"));
	AppendStr(FString::Printf(TEXT("--%s--\r\n"), *Boundary));

	// First upload the file, then submit the task
	auto UploadReq = MakeReq(BaseURL + TEXT("/upload"), TEXT("POST"));
	UploadReq->SetHeader(TEXT("Content-Type"),
		FString::Printf(TEXT("multipart/form-data; boundary=%s"), *Boundary));
	UploadReq->SetContent(Body);

	// Use a two-step: upload file → get token → submit task
	UploadReq->OnProcessRequestComplete().BindLambda(
		[this, OnComplete, OnFailed, OnProgress]
		(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK)
		{
			if (!bOK || !Res.IsValid() || Res->GetResponseCode() != 200)
			{
				// Fallback: use base64 data URI directly
				// (Tripo3D also accepts image_url as a public URL or data URI in some versions)
				OnFailed.ExecuteIfBound(FString::Printf(
					TEXT("[Tripo3D] Upload error (%d). Check API key & plan."),
					Res.IsValid() ? Res->GetResponseCode() : 0));
				return;
			}

			auto Json = BridgeUtil::ParseJSON(Res->GetContentAsString());
			if (!Json.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[Tripo3D] Upload parse error.")); return; }

			// Extract image token
			FString ImageToken;
			TSharedPtr<FJsonObject> Data = Json->GetObjectField(TEXT("data"));
			if (Data.IsValid()) ImageToken = Data->GetStringField(TEXT("image_token"));

			if (ImageToken.IsEmpty())
			{ OnFailed.ExecuteIfBound(TEXT("[Tripo3D] No image_token in upload response.")); return; }

			OnProgress.ExecuteIfBound(TEXT("[Tripo3D] Image uploaded. Submitting task..."), 20);

			// Submit generation task
			TSharedPtr<FJsonObject> TaskBody = MakeShareable(new FJsonObject());
			TaskBody->SetStringField(TEXT("type"), TEXT("image_to_model"));

			TSharedPtr<FJsonObject> FileObj = MakeShareable(new FJsonObject());
			FileObj->SetStringField(TEXT("type"),        TEXT("jpg"));
			FileObj->SetStringField(TEXT("file_token"),  ImageToken);
			TaskBody->SetObjectField(TEXT("file"),       FileObj);

			FString TaskJson;
			TSharedRef<TJsonWriter<>> W = TJsonWriterFactory<>::Create(&TaskJson);
			FJsonSerializer::Serialize(TaskBody.ToSharedRef(), W);

			auto TaskReq = MakeReq(BaseURL + TEXT("/task"), TEXT("POST"));
			TaskReq->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
			TaskReq->SetContentAsString(TaskJson);
			TaskReq->OnProcessRequestComplete().BindRaw(this, &FTripo3DHandler::OnSubmitResponse,
				OnComplete, OnFailed, OnProgress);
			TaskReq->ProcessRequest();
		});

	UploadReq->ProcessRequest();
}

void FTripo3DHandler::OnSubmitResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	if (!bOK || !Res.IsValid())
	{ OnFailed.ExecuteIfBound(TEXT("[Tripo3D] Network error.")); return; }

	int32 Code = Res->GetResponseCode();
	if (Code != 200 && Code != 201)
	{ OnFailed.ExecuteIfBound(FString::Printf(TEXT("[Tripo3D] Error %d: %s"), Code, *Res->GetContentAsString())); return; }

	auto Json = BridgeUtil::ParseJSON(Res->GetContentAsString());
	if (!Json.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[Tripo3D] Parse error.")); return; }

	FString TaskId;
	TSharedPtr<FJsonObject> Data = Json->GetObjectField(TEXT("data"));
	if (Data.IsValid()) TaskId = Data->GetStringField(TEXT("task_id"));

	if (TaskId.IsEmpty()) { OnFailed.ExecuteIfBound(TEXT("[Tripo3D] No task_id returned.")); return; }

	OnProgress.ExecuteIfBound(TEXT("[Tripo3D] Task submitted, generating 3D..."), 25);
	Poll(TaskId, OnComplete, OnFailed, OnProgress);
}

void FTripo3DHandler::Poll(const FString& TaskId,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	auto Req = MakeReq(BaseURL + TEXT("/task/") + TaskId, TEXT("GET"));
	Req->OnProcessRequestComplete().BindRaw(this, &FTripo3DHandler::OnPollResponse,
		TaskId, OnComplete, OnFailed, OnProgress);
	Req->ProcessRequest();
}

void FTripo3DHandler::OnPollResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FString TaskId, FOn3DComplete OnComplete, FOn3DFailed OnFailed, FOn3DProgress OnProgress)
{
	// 첫 번째 Sleep 교체: 네트워크 오류 등으로 응답을 제대로 못 받았을 때
	if (!bOK || !Res.IsValid())
	{
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this, TaskId, OnComplete, OnFailed, OnProgress](float DeltaTime)
			{
				Poll(TaskId, OnComplete, OnFailed, OnProgress);
				return false;
			}), 3.0f);
		return;
	}

	auto Json = BridgeUtil::ParseJSON(Res->GetContentAsString());
	if (!Json.IsValid()) { OnFailed.ExecuteIfBound(TEXT("[Tripo3D] Poll parse error.")); return; }

	TSharedPtr<FJsonObject> Data = Json->GetObjectField(TEXT("data"));
	FString                 Status = Data.IsValid() ? Data->GetStringField(TEXT("status")) : TEXT("");
	int32                   Prog = Data.IsValid() ? (int32)Data->GetNumberField(TEXT("progress")) : 0;

	OnProgress.ExecuteIfBound(FString::Printf(TEXT("[Tripo3D] %s (%d%%)"), *Status, Prog),
		FMath::Clamp(25 + Prog / 2, 25, 88));

	if (Status == TEXT("success"))
	{
		FString GlbURL;

		// 디버깅용 로그
		UE_LOG(LogTemp, Warning, TEXT("[Tripo3D] Raw Poll Response: %s"), *Res->GetContentAsString());

		TSharedPtr<FJsonObject> Output = Data->GetObjectField(TEXT("output"));
		if (Output.IsValid())
		{
			if (Output->HasTypedField<EJson::String>(TEXT("pbr_model")))
			{
				GlbURL = Output->GetStringField(TEXT("pbr_model"));
			}
			else if (Output->HasTypedField<EJson::String>(TEXT("model")))
			{
				GlbURL = Output->GetStringField(TEXT("model"));
			}
		}

		if (GlbURL.IsEmpty())
		{
			OnFailed.ExecuteIfBound(TEXT("[Tripo3D] No model URL in output. Check Output Log!"));
			return;
		}

		OnProgress.ExecuteIfBound(TEXT("[Tripo3D] Done! Downloading..."), 92);
		OnComplete.ExecuteIfBound(GlbURL);
	}
	// 네가 올린 코드에서 생략되었던 아랫부분
	else if (Status == TEXT("failed") || Status == TEXT("cancelled"))
	{
		OnFailed.ExecuteIfBound(FString::Printf(TEXT("[Tripo3D] Task %s."), *Status));
	}
	else
	{
		// 두 번째 Sleep 교체: API 서버에서 아직 생성 중(running, queued 등)일 때
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this, TaskId, OnComplete, OnFailed, OnProgress](float DeltaTime)
			{
				Poll(TaskId, OnComplete, OnFailed, OnProgress);
				return false;
			}), 3.0f);
	}
}

void FTripo3DHandler::Download(const FString& URL, const FString& SavePath,
	FOn3DComplete OnComplete, FOn3DFailed OnFailed)
{
	auto Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(URL); Req->SetVerb(TEXT("GET"));
	Req->OnProcessRequestComplete().BindRaw(this, &FTripo3DHandler::OnDownloadResponse,
		SavePath, OnComplete, OnFailed);
	Req->ProcessRequest();
}

void FTripo3DHandler::OnDownloadResponse(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bOK,
	FString SavePath, FOn3DComplete OnComplete, FOn3DFailed OnFailed)
{
	if (!bOK || !Res.IsValid() || Res->GetResponseCode() != 200)
	{ OnFailed.ExecuteIfBound(TEXT("[Tripo3D] Download failed.")); return; }
	if (!BridgeUtil::SaveResponse(Res, SavePath))
	{ OnFailed.ExecuteIfBound(FString::Printf(TEXT("[Tripo3D] Cannot save: %s"), *SavePath)); return; }
	OnComplete.ExecuteIfBound(SavePath);
}
