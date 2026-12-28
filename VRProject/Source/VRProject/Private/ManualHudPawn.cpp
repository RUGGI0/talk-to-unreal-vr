#include "ManualHudPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "ManualAssistantGameMode.h"
#include "MotionControllerComponent.h"

AManualHudPawn::AManualHudPawn()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin"));

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("HeadsetCamera"));
    Camera->SetupAttachment(RootComponent);
    Camera->bLockToHmd = true;
    Camera->SetFieldOfView(75.f);
    auto& HudExposure = Camera->PostProcessSettings;
    HudExposure.bOverride_AutoExposureMethod = true;
    HudExposure.AutoExposureMethod = AEM_Manual;
    HudExposure.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    HudExposure.AutoExposureApplyPhysicalCameraExposure = false;
    HudExposure.bOverride_AutoExposureBias = true;
    HudExposure.AutoExposureBias = 0.f;
    HudExposure.bOverride_BloomIntensity = true;
    HudExposure.BloomIntensity = 0.f;

    // At 150 cm, the two panels leave a 38 cm gap through the middle of the view.
    ConversationPanel = CreatePanel(TEXT("AssistantPanel"), FVector(150, -51, 15), FIntPoint(480, 555));
    ManualPanel = CreatePanel(TEXT("ManualPanel"), FVector(150, 61, 15), FIntPoint(630, 555));

    ControllerAim = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightControllerAim"));
    ControllerAim->SetupAttachment(RootComponent);
    ControllerAim->SetTrackingMotionSource(TEXT("RightAim"));

    Pointer = CreateDefaultSubobject<UWidgetInteractionComponent>(TEXT("HudPointer"));
    Pointer->SetupAttachment(ControllerAim);
    Pointer->InteractionDistance = 400.f;
}

UWidgetComponent* AManualHudPawn::CreatePanel(FName Name, const FVector& Position, const FIntPoint& Size)
{
    UWidgetComponent* Panel = CreateDefaultSubobject<UWidgetComponent>(Name);
    Panel->SetupAttachment(Camera);
    Panel->SetRelativeLocation(Position);
    Panel->SetRelativeRotation(FRotator(0, 180, 0));
    Panel->SetRelativeScale3D(FVector(2.0 / 15.0));
    Panel->SetWidgetSpace(EWidgetSpace::World);
    Panel->SetDrawSize(FVector2D(Size.X, Size.Y));
    Panel->SetBlendMode(EWidgetBlendMode::Opaque);
    Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
    Panel->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    return Panel;
}

void AManualHudPawn::SetPanels(const TSharedRef<SWidget>& Conversation, const TSharedRef<SWidget>& Manual,
    bool bDesktopPreview)
{
    ConversationPanel->SetSlateWidget(Conversation);
    ManualPanel->SetSlateWidget(Manual);
    if (bDesktopPreview)
    {
        Pointer->InteractionSource = EWidgetInteractionSource::Mouse;
    }
}

void AManualHudPawn::ClearPanels()
{
    ConversationPanel->SetSlateWidget(nullptr);
    ManualPanel->SetSlateWidget(nullptr);
}

void AManualHudPawn::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAction(TEXT("ManualClick"), IE_Pressed, this, &AManualHudPawn::PressPointer);
    Input->BindAction(TEXT("ManualClick"), IE_Released, this, &AManualHudPawn::ReleasePointer);
    Input->BindAction(TEXT("ManualPrevious"), IE_Pressed, this, &AManualHudPawn::PreviousPage);
    Input->BindAction(TEXT("ManualNext"), IE_Pressed, this, &AManualHudPawn::NextPage);
}

void AManualHudPawn::PressPointer()
{
    Pointer->PressPointerKey(EKeys::LeftMouseButton);
}

void AManualHudPawn::ReleasePointer()
{
    Pointer->ReleasePointerKey(EKeys::LeftMouseButton);
}

void AManualHudPawn::PreviousPage()
{
    if (auto* Mode = GetWorld()->GetAuthGameMode<AManualAssistantGameMode>())
    {
        Mode->PreviousPage();
    }
}

void AManualHudPawn::NextPage()
{
    if (auto* Mode = GetWorld()->GetAuthGameMode<AManualAssistantGameMode>())
    {
        Mode->NextPage();
    }
}
