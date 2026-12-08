#include "MyPlayerController.h"
#include "Practice.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "MyGameState.h"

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
	if (!IsLocalController() || ResultWidgetClass == nullptr)
	{
		return;
	}

	if (ResultWidget == nullptr)
	{
		ResultWidget = CreateWidget<UUserWidget>(this, ResultWidgetClass);
		if (ResultWidget == nullptr)
		{
			return;
		}
		ResultWidget->AddToViewport();
	}

	UTextBlock* ResultText = Cast<UTextBlock>(ResultWidget->GetWidgetFromName(TEXT("ResultText")));
	if (ResultText != nullptr)
	{
		ResultText->SetText(FText::FromString(bWin ? TEXT("YOU WIN") : TEXT("GAME OVER")));
	}

	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly());
}

void AMyPlayerController::Client_ShowResult_Implementation(bool bWin)
{
	APawn* MyPawn = GetPawn();
	if (MyPawn != nullptr)
	{
		MyPawn->DisableInput(this);
	}

	ShowResult(bWin);
}

void AMyPlayerController::RequestRestart()
{
	if (!HasAuthority())
	{
		return;
	}

	const AMyGameState* MyGameState = GetWorld()->GetGameState<AMyGameState>();
	if (MyGameState == nullptr || !MyGameState->IsMatchOver())
	{
		return;
	}

	GetWorld()->ServerTravel(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson?listen"));
}
