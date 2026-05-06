#pragma once

#include "CoreMinimal.h"
#include "Http.h"

// Shared delegates used by all backends
DECLARE_DELEGATE_OneParam (FOn3DComplete,  const FString& /*DownloadURL or FilePath*/);
DECLARE_DELEGATE_OneParam (FOn3DFailed,    const FString& /*ErrorMessage*/);
DECLARE_DELEGATE_TwoParams(FOn3DProgress,  const FString& /*StatusText*/, int32 /*0-100*/);
