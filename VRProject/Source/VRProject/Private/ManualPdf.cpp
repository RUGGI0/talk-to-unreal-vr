#include "ManualPdf.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <commdlg.h>
#include <winrt/Windows.Data.Pdf.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#endif

FString ManualPdf::ChooseFile(void* OwnerWindow)
{
#if PLATFORM_WINDOWS
    TArray<WCHAR> Filename;
    Filename.SetNumZeroed(32768);
    OPENFILENAMEW Dialog{};
    Dialog.lStructSize = sizeof(Dialog);
    Dialog.hwndOwner = static_cast<HWND>(OwnerWindow);
    Dialog.lpstrFilter = L"PDF documents (*.pdf)\0*.pdf\0";
    Dialog.lpstrFile = Filename.GetData();
    Dialog.nMaxFile = Filename.Num();
    Dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&Dialog) ? FString(Filename.GetData()) : FString();
#else
    return FString();
#endif
}

FManualPdfPage ManualPdf::RenderPage(const FString& Path, int32 PageIndex)
{
    FManualPdfPage Result;
#if PLATFORM_WINDOWS
    using namespace winrt::Windows::Data::Pdf;
    using namespace winrt::Windows::Storage;
    using namespace winrt::Windows::Storage::Streams;

    try
    {
        // The background worker is the only thread that touches the WinRT PDF objects.
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        ON_SCOPE_EXIT { winrt::uninit_apartment(); };
        FString WindowsPath = Path;
        FPaths::MakePlatformFilename(WindowsPath);
        const auto File = StorageFile::GetFileFromPathAsync(winrt::hstring(*WindowsPath)).get();
        const auto Document = PdfDocument::LoadFromFileAsync(File).get();
        Result.PageCount = static_cast<int32>(Document.PageCount());
        if (PageIndex < 0 || PageIndex >= Result.PageCount)
        {
            Result.Error = TEXT("That page is unavailable in this PDF.");
            return Result;
        }

        const auto Page = Document.GetPage(static_cast<uint32>(PageIndex));
        const auto Size = Page.Size();
        const float Scale = 1500.f / FMath::Max(Size.Width, Size.Height);
        PdfPageRenderOptions Options;
        Options.DestinationWidth(FMath::Max(1, FMath::RoundToInt(Size.Width * Scale)));
        Options.DestinationHeight(FMath::Max(1, FMath::RoundToInt(Size.Height * Scale)));
        Options.BitmapEncoderId(winrt::Windows::Graphics::Imaging::BitmapEncoder::PngEncoderId());
        Options.BackgroundColor({255, 255, 255, 255});

        InMemoryRandomAccessStream Stream;
        Page.RenderToStreamAsync(Stream, Options).get();
        const auto ByteCount = static_cast<uint32>(Stream.Size());
        DataReader Reader(Stream.GetInputStreamAt(0));
        const uint32 Loaded = Reader.LoadAsync(ByteCount).get();
        Result.Image.SetNumUninitialized(Loaded);
        Reader.ReadBytes(winrt::array_view<uint8>(Result.Image.GetData(), Result.Image.GetData() + Loaded));
        Page.Close();
    }
    catch (const winrt::hresult_error& Error)
    {
        Result.Error = FString::Printf(TEXT("Could not open this PDF (%08X)."),
            static_cast<uint32>(Error.code().value));
    }
#else
    Result.Error = TEXT("PDF loading is available in the Windows preview.");
#endif
    return Result;
}
