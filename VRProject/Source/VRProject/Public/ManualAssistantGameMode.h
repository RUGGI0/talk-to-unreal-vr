#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Styling/SlateBrush.h"
#include "ManualAssistantGameMode.generated.h"

class AManualHudPawn;
class SBox;
class SEditableTextBox;
class SScrollBox;
class SWidget;
class UTexture2D;
struct FManualPdfPage;

UCLASS()
class VRPROJECT_API AManualAssistantGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AManualAssistantGameMode();
    virtual void StartPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UFUNCTION(BlueprintCallable, Category = "Assembly Manual")
    void NextPage();

    UFUNCTION(BlueprintCallable, Category = "Assembly Manual")
    void PreviousPage();

    UFUNCTION(BlueprintCallable, Category = "Assembly Assistant")
    void SubmitQuestion(const FString& Question);

private:
    TSharedRef<SWidget> BuildConversationPanel();
    TSharedRef<SWidget> BuildManualPanel();
    void OpenPdf();
    void RequestPage(const FString& Path, int32 PageIndex);
    void ShowPage(const FString& Path, int32 PageIndex, FManualPdfPage Page);
    void AddMessage(const FString& Speaker, const FString& Message);

    UFUNCTION()
    void OnQueryCompleted(const FString& Status, const FString& Reply, const FString& Error);

    UFUNCTION()
    void OnQueryFailed(const FString& Status, const FString& Reply, const FString& Error);

    TSharedPtr<SWidget> Panel;
    TSharedPtr<SBox> PageSurface;
    TSharedPtr<SScrollBox> Conversation;
    TSharedPtr<SEditableTextBox> QuestionBox;
    FSlateBrush PageBrush;
    FString ManualPath;
    FText ManualStatus;
    int32 PageIndex = 0;
    int32 PageCount = 0;
    bool bPageLoading = false;
    bool bWaitingForReply = false;

    UPROPERTY()
    TObjectPtr<AManualHudPawn> HudPawn;

    UPROPERTY()
    TObjectPtr<UTexture2D> PageTexture;
};
