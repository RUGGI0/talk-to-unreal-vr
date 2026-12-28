#include "IOpenXRExtensionPlugin.h"
#include "IOpenXRHMDModule.h"
#include "Modules/ModuleManager.h"
#include "OpenXRCore.h"
#include "Templates/BitCast.h"

DEFINE_LOG_CATEGORY_STATIC(LogManualPassthrough, Log, All);

class FManualPassthroughModule final : public IModuleInterface, public IOpenXRExtensionPlugin
{
public:
    void StartupModule() override
    {
        RegisterOpenXRExtensionModularFeature();
    }

    void ShutdownModule() override
    {
        UnregisterOpenXRExtensionModularFeature();
    }

    FString GetDisplayName() override
    {
        return TEXT("Talk to Unreal Passthrough");
    }

    bool GetOptionalExtensions(TArray<const ANSICHAR*>& Extensions) override
    {
        Extensions.Add(XR_FB_PASSTHROUGH_EXTENSION_NAME);
        return true;
    }

    void PostCreateSession(XrSession Session) override
    {
        IOpenXRHMDModule& OpenXR = IOpenXRHMDModule::Get();
        if (!OpenXR.IsExtensionEnabled(TEXT("XR_FB_passthrough")))
        {
            UE_LOG(LogManualPassthrough, Warning, TEXT("The OpenXR runtime did not enable XR_FB_passthrough."));
            return;
        }

        const XrInstance Instance = OpenXR.GetInstance();
        PFN_xrCreatePassthroughFB CreatePassthrough = nullptr;
        PFN_xrCreatePassthroughLayerFB CreateLayer = nullptr;
        if (!Resolve(Instance, "xrCreatePassthroughFB", CreatePassthrough)
            || !Resolve(Instance, "xrDestroyPassthroughFB", DestroyPassthrough)
            || !Resolve(Instance, "xrCreatePassthroughLayerFB", CreateLayer)
            || !Resolve(Instance, "xrDestroyPassthroughLayerFB", DestroyLayer))
        {
            UE_LOG(LogManualPassthrough, Warning, TEXT("The OpenXR runtime did not expose the passthrough functions."));
            return;
        }

        XrPassthroughCreateInfoFB CreateInfo{};
        CreateInfo.type = XR_TYPE_PASSTHROUGH_CREATE_INFO_FB;
        CreateInfo.flags = XR_PASSTHROUGH_IS_RUNNING_AT_CREATION_BIT_FB;
        XrPassthroughFB NewPassthrough = XR_NULL_HANDLE;
        const XrResult CreateResult = CreatePassthrough(Session, &CreateInfo, &NewPassthrough);
        if (XR_FAILED(CreateResult))
        {
            UE_LOG(LogManualPassthrough, Warning, TEXT("Could not start passthrough (%s)."), OpenXRResultToString(CreateResult));
            return;
        }

        XrPassthroughLayerCreateInfoFB LayerInfo{};
        LayerInfo.type = XR_TYPE_PASSTHROUGH_LAYER_CREATE_INFO_FB;
        LayerInfo.passthrough = NewPassthrough;
        LayerInfo.flags = XR_PASSTHROUGH_IS_RUNNING_AT_CREATION_BIT_FB;
        LayerInfo.purpose = XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB;
        XrPassthroughLayerFB NewLayer = XR_NULL_HANDLE;
        const XrResult LayerResult = CreateLayer(Session, &LayerInfo, &NewLayer);
        if (XR_FAILED(LayerResult))
        {
            DestroyPassthrough(NewPassthrough);
            UE_LOG(LogManualPassthrough, Warning, TEXT("Could not create the passthrough layer (%s)."), OpenXRResultToString(LayerResult));
            return;
        }

        Passthrough = NewPassthrough;
        CompositionLayer.type = XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB;
        CompositionLayer.layerHandle = NewLayer;
        ActiveSession = Session;
        UE_LOG(LogManualPassthrough, Log, TEXT("OpenXR passthrough underlay created."));
    }

    void UpdateCompositionLayers_RHIThread(XrSession Session, TArray<XrCompositionLayerBaseHeader*>& Headers) override
    {
        if (Session == ActiveSession && !Headers.IsEmpty())
        {
            Headers.Insert(reinterpret_cast<XrCompositionLayerBaseHeader*>(&CompositionLayer), 0);
        }
    }

    void OnDestroySession(XrSession Session) override
    {
        // The OpenXR plugin flushes frame submission before invoking this callback.
        if (Session == ActiveSession)
        {
            ActiveSession = XR_NULL_HANDLE;
            DestroyLayer(CompositionLayer.layerHandle);
            DestroyPassthrough(Passthrough);
            CompositionLayer = {};
            Passthrough = XR_NULL_HANDLE;
        }
    }

private:
    template <typename Function>
    static bool Resolve(XrInstance Instance, const char* Name, Function& Out)
    {
        PFN_xrVoidFunction FunctionPointer = nullptr;
        const XrResult Result = OpenXRDynamicAPI::xrGetInstanceProcAddr(Instance, Name, &FunctionPointer);
        Out = XR_SUCCEEDED(Result) ? BitCast<Function>(FunctionPointer) : nullptr;
        return Out != nullptr;
    }

    PFN_xrDestroyPassthroughFB DestroyPassthrough = nullptr;
    PFN_xrDestroyPassthroughLayerFB DestroyLayer = nullptr;
    XrSession ActiveSession = XR_NULL_HANDLE;
    XrPassthroughFB Passthrough = XR_NULL_HANDLE;
    XrCompositionLayerPassthroughFB CompositionLayer{};
};

IMPLEMENT_MODULE(FManualPassthroughModule, ManualPassthrough)
