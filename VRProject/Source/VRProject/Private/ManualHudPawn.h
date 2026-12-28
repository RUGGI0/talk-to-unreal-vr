#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ManualHudPawn.generated.h"

class UCameraComponent;
class UMotionControllerComponent;
class UWidgetComponent;
class UWidgetInteractionComponent;
class SWidget;

UCLASS()
class AManualHudPawn : public APawn
{
    GENERATED_BODY()

public:
    AManualHudPawn();
    void SetPanels(const TSharedRef<SWidget>& Conversation, const TSharedRef<SWidget>& Manual,
        bool bDesktopPreview);
    void ClearPanels();

protected:
    void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
    UWidgetComponent* CreatePanel(FName Name, const FVector& Position, const FIntPoint& Size);
    void PressPointer();
    void ReleasePointer();
    void PreviousPage();
    void NextPage();

    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY()
    TObjectPtr<UMotionControllerComponent> ControllerAim;

    UPROPERTY()
    TObjectPtr<UWidgetInteractionComponent> Pointer;

    UPROPERTY()
    TObjectPtr<UWidgetComponent> ConversationPanel;

    UPROPERTY()
    TObjectPtr<UWidgetComponent> ManualPanel;
};
