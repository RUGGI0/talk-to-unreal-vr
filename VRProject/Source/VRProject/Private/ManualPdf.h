#pragma once

#include "CoreMinimal.h"

struct FManualPdfPage
{
    TArray<uint8> Image;
    int32 PageCount = 0;
    FString Error;
};

namespace ManualPdf
{
    FString ChooseFile(void* OwnerWindow);
    FManualPdfPage RenderPage(const FString& Path, int32 PageIndex);
}
