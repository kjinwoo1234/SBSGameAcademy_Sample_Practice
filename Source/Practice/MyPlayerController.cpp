#include "MyPlayerController.h"
#include "Practice.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

void AMyPlayerController::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	PLOG_S(Warning);
}

void AMyPlayerController::OnPossess(APawn* InPawn)
{
	PLOG(Warning, TEXT("Possess %s"), *InPawn->GetName());
	Super::OnPossess(InPawn);
}

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMode(FInputModeGameOnly());

	if (IsLocalController() && HudClass != nullptr)
	{
		HudWidget = CreateWidget<UUserWidget>(this, HudClass);
		if (HudWidget != nullptr)
		{
			HudWidget->AddToViewport();
		}
	}
}


void AMyPlayerController::ShowResult(bool bWin)
{
	if (ResultWidgetClass == nullptr)
	{
		return;
	}

	UUserWidget* ResultWidget = CreateWidget<UUserWidget>(this, ResultWidgetClass);
	if (ResultWidget == nullptr)
	{
		return;
	}

	UTextBlock* ResultText = Cast<UTextBlock>(ResultWidget->GetWidgetFromName(TEXT("ResultText")));
	if (ResultText != nullptr)
	{
		ResultText->SetText(FText::FromString(bWin ? TEXT("YOU WIN") : TEXT("GAME OVER")));
	}

	ResultWidget->AddToViewport();

	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly());
	UGameplayStatics::SetGamePaused(this, true);
}
