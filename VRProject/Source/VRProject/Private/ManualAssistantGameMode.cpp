#include "ManualAssistantGameMode.h"

#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericWindow.h"
#include "ImageUtils.h"
#include "LocalTextQuery.h"
#include "ManualHudPawn.h"
#include "ManualPdf.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    const FLinearColor Background(0.018f, 0.029f, 0.046f);
    const FLinearColor Surface(0.037f, 0.052f, 0.075f);
    const FLinearColor PageWell(0.022f, 0.034f, 0.054f);
    const FLinearColor MutedText(0.57f, 0.65f, 0.74f);
    const FLinearColor Accent(0.29f, 0.74f, 0.88f);

    FText Label(const TCHAR* Text)
    {
        return FText::FromString(Text);
    }

    FSlateFontInfo Font(int32 Size, bool bBold = false)
    {
        return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
    }
}

AManualAssistantGameMode::AManualAssistantGameMode()
{
    DefaultPawnClass = nullptr;
    PageBrush.ImageType = ESlateBrushImageType::FullColor;
}

void AManualAssistantGameMode::StartPlay()
{
    Super::StartPlay();
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    APlayerController* Player = GetWorld()->GetFirstPlayerController();
    if (!Viewport || !Player)
    {
        return;
    }

    ManualStatus = Label(TEXT("Open a PDF to view the assembly instructions."));
    const TSharedRef<SWidget> ConversationWidget = BuildConversationPanel();
    const TSharedRef<SWidget> ManualWidget = BuildManualPanel();
    const bool bStereo = GEngine && GEngine->IsStereoscopic3D(Viewport->Viewport);
    const bool bPreviewHud = FParse::Param(FCommandLine::Get(), TEXT("ManualHudPreview"));
    if (bStereo || bPreviewHud)
    {
        HudPawn = GetWorld()->SpawnActor<AManualHudPawn>();
        if (HudPawn)
        {
            HudPawn->SetPanels(ConversationWidget, ManualWidget, !bStereo);
            Player->Possess(HudPawn);
            Player->SetInputMode(FInputModeGameOnly());
            Player->bShowMouseCursor = !bStereo;
        }
    }
    if (!HudPawn)
    {
        Panel = SNew(SBorder)
            .Padding(24.f)
            .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
            .BorderBackgroundColor(Background)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
                [
                    SNew(STextBlock).Text(Label(TEXT("Talk to Unreal"))).Font(Font(24, true))
                ]
                + SVerticalBox::Slot().FillHeight(1.f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(0.39f).Padding(0.f, 0.f, 8.f, 0.f)
                    [
                        ConversationWidget
                    ]
                    + SHorizontalBox::Slot().FillWidth(0.61f).Padding(8.f, 0.f, 0.f, 0.f)
                    [
                        ManualWidget
                    ]
                ]
            ];

        Viewport->AddViewportWidgetContent(Panel.ToSharedRef());
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(QuestionBox);
        Player->SetInputMode(InputMode);
        Player->bShowMouseCursor = true;
    }

    FString StartupPdf;
    if (FParse::Value(FCommandLine::Get(), TEXT("ManualPDF="), StartupPdf) && !StartupPdf.IsEmpty())
    {
        RequestPage(FPaths::ConvertRelativePathToFull(StartupPdf), 0);
    }
}

TSharedRef<SWidget> AManualAssistantGameMode::BuildConversationPanel()
{
    return SNew(SBorder)
        .Padding(16.f)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(Surface)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
            [
                SNew(STextBlock).Text(Label(TEXT("Assistant"))).Font(Font(18, true))
            ]
            + SVerticalBox::Slot().FillHeight(1.f)
            [
                SAssignNew(Conversation, SScrollBox)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
                [
                    SAssignNew(QuestionBox, SEditableTextBox)
                    .Font(Font(14))
                    .HintText(Label(TEXT("Type a question in English")))
                    .IsReadOnly_Lambda([this] { return bWaitingForReply; })
                    .ClearKeyboardFocusOnCommit(false)
                    .OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type Type)
                    {
                        if (Type == ETextCommit::OnEnter)
                        {
                            SubmitQuestion(Text.ToString());
                        }
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton)
                    .Text(Label(TEXT("Send")))
                    .ContentPadding(FMargin(12.f, 6.f))
                    .IsEnabled_Lambda([this] { return !bWaitingForReply; })
                    .OnClicked_Lambda([this]
                    {
                        SubmitQuestion(QuestionBox->GetText().ToString());
                        return FReply::Handled().SetUserFocus(QuestionBox.ToSharedRef());
                    })
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
            [
                SNew(STextBlock)
                .Font(Font(11))
                .ColorAndOpacity(MutedText)
                .Text_Lambda([this]
                {
                    return bWaitingForReply ? Label(TEXT("Waiting for the local server.")) : FText::GetEmpty();
                })
            ]
        ];
}

TSharedRef<SWidget> AManualAssistantGameMode::BuildManualPanel()
{
    return SNew(SBorder)
        .Padding(16.f)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(Surface)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
                [
                    SNew(STextBlock)
                    .Font(Font(18, true))
                    .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                    .Text_Lambda([this]
                    {
                        return ManualPath.IsEmpty() ? Label(TEXT("Assembly manual"))
                            : FText::FromString(FPaths::GetCleanFilename(ManualPath));
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(10.f, 0.f, 0.f, 0.f)
                [
                    SNew(SButton)
                    .Text(Label(TEXT("Open PDF")))
                    .ContentPadding(FMargin(12.f, 6.f))
                    .IsEnabled_Lambda([this] { return !bPageLoading; })
                    .OnClicked_Lambda([this] { OpenPdf(); return FReply::Handled(); })
                ]
            ]
            + SVerticalBox::Slot().FillHeight(1.f)
            [
                SNew(SBorder)
                .Padding(12.f)
                .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor(PageWell)
                [
                    SAssignNew(PageSurface, SBox)
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    [
                        SNew(STextBlock)
                        .Font(Font(14))
                        .ColorAndOpacity(MutedText)
                        .Text_Lambda([this] { return ManualStatus; })
                    ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton)
                    .Text(Label(TEXT("Previous")))
                    .ContentPadding(FMargin(12.f, 6.f))
                    .IsEnabled_Lambda([this] { return !bPageLoading && PageIndex > 0; })
                    .OnClicked_Lambda([this] { PreviousPage(); return FReply::Handled(); })
                ]
                + SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [
                    SNew(STextBlock)
                    .Font(Font(13, true))
                    .ColorAndOpacity(Accent)
                    .Text_Lambda([this]
                    {
                        return PageCount == 0 ? FText::GetEmpty()
                            : FText::FromString(FString::Printf(TEXT("Page %d / %d"), PageIndex + 1, PageCount));
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton)
                    .Text(Label(TEXT("Next")))
                    .ContentPadding(FMargin(12.f, 6.f))
                    .IsEnabled_Lambda([this] { return !bPageLoading && PageIndex + 1 < PageCount; })
                    .OnClicked_Lambda([this] { NextPage(); return FReply::Handled(); })
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
            [
                SNew(STextBlock)
                .Font(Font(11))
                .ColorAndOpacity(MutedText)
                .Text_Lambda([this] { return PageTexture ? ManualStatus : FText::GetEmpty(); })
            ]
        ];
}

void AManualAssistantGameMode::OpenPdf()
{
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    const TSharedPtr<SWindow> Window = Viewport ? Viewport->GetWindow() : nullptr;
    const TSharedPtr<FGenericWindow> NativeWindow = Window ? Window->GetNativeWindow() : nullptr;
    const FString Path = ManualPdf::ChooseFile(NativeWindow ? NativeWindow->GetOSWindowHandle() : nullptr);
    if (!Path.IsEmpty())
    {
        RequestPage(Path, 0);
    }
}

void AManualAssistantGameMode::NextPage()
{
    if (!bPageLoading && PageIndex + 1 < PageCount)
    {
        RequestPage(ManualPath, PageIndex + 1);
    }
}

void AManualAssistantGameMode::PreviousPage()
{
    if (!bPageLoading && PageIndex > 0)
    {
        RequestPage(ManualPath, PageIndex - 1);
    }
}

void AManualAssistantGameMode::RequestPage(const FString& Path, int32 TargetPage)
{
    bPageLoading = true;
    ManualStatus = Label(TEXT("Loading PDF page."));
    const TWeakObjectPtr<AManualAssistantGameMode> WeakThis(this);
    Async(EAsyncExecution::ThreadPool, [WeakThis, Path, TargetPage]
    {
        FManualPdfPage Page = ManualPdf::RenderPage(Path, TargetPage);
        AsyncTask(ENamedThreads::GameThread, [WeakThis, Path, TargetPage, Page = MoveTemp(Page)]() mutable
        {
            if (auto* GameMode = WeakThis.Get(); GameMode && GameMode->PageSurface.IsValid())
            {
                GameMode->ShowPage(Path, TargetPage, MoveTemp(Page));
            }
        });
    });
}

void AManualAssistantGameMode::ShowPage(const FString& Path, int32 TargetPage, FManualPdfPage Page)
{
    bPageLoading = false;
    if (!Page.Error.IsEmpty())
    {
        ManualStatus = FText::FromString(Page.Error);
        return;
    }

    UTexture2D* Texture = FImageUtils::ImportBufferAsTexture2D(Page.Image);
    if (!Texture)
    {
        ManualStatus = Label(TEXT("The PDF page could not be displayed."));
        return;
    }

    PageTexture = Texture;
    PageBrush.SetResourceObject(Texture);
    PageBrush.SetImageSize(FVector2D(Texture->GetSizeX(), Texture->GetSizeY()));
    PageSurface->SetHAlign(HAlign_Fill);
    PageSurface->SetVAlign(VAlign_Fill);
    PageSurface->SetContent(
        SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
        [
            SNew(SImage).Image(&PageBrush)
        ]);
    ManualPath = Path;
    PageCount = Page.PageCount;
    PageIndex = TargetPage;
    ManualStatus = FText::GetEmpty();
}

void AManualAssistantGameMode::SubmitQuestion(const FString& Question)
{
    const FString Trimmed = Question.TrimStartAndEnd();
    if (!Conversation.IsValid() || bWaitingForReply || Trimmed.IsEmpty())
    {
        return;
    }

    QuestionBox->SetText(FText::GetEmpty());
    AddMessage(TEXT("You"), Trimmed);
    bWaitingForReply = true;
    ULocalTextQuery* Query = ULocalTextQuery::SendLocalTextQuery(this, Trimmed);
    Query->Completed.AddDynamic(this, &AManualAssistantGameMode::OnQueryCompleted);
    Query->Failed.AddDynamic(this, &AManualAssistantGameMode::OnQueryFailed);
    Query->Activate();
}

void AManualAssistantGameMode::OnQueryCompleted(const FString& Status, const FString& Reply, const FString&)
{
    bWaitingForReply = false;
    AddMessage(Status == TEXT("echo") ? TEXT("Server � echo test") : TEXT("Assistant"), Reply);
}

void AManualAssistantGameMode::OnQueryFailed(const FString&, const FString&, const FString& Error)
{
    bWaitingForReply = false;
    AddMessage(TEXT("Connection"), Error);
}

void AManualAssistantGameMode::AddMessage(const FString& Speaker, const FString& Message)
{
    if (!Conversation.IsValid())
    {
        return;
    }

    Conversation->AddSlot().Padding(0.f, 0.f, 8.f, 10.f)
    [
        SNew(SBorder)
        .Padding(10.f)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(PageWell)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
            [
                SNew(STextBlock).Text(FText::FromString(Speaker)).Font(Font(11, true)).ColorAndOpacity(Accent)
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(STextBlock).Text(FText::FromString(Message)).Font(Font(14)).AutoWrapText(true)
            ]
        ]
    ];
    Conversation->ScrollToEnd();
}

void AManualAssistantGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsValid(HudPawn))
    {
        HudPawn->ClearPanels();
    }
    if (Panel.IsValid())
    {
        if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
        {
            Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
        }
        Panel.Reset();
    }
    QuestionBox.Reset();
    Conversation.Reset();
    PageSurface.Reset();
    Super::EndPlay(Reason);
}
