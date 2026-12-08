#include "MyGameMode.h"
#include "Practice.h"
#include "MyCharacter.h"
#include "MyPlayerController.h"
#include "MyPlayerState.h"
#include "MyGameState.h"
#include "UObject/ConstructorHelpers.h"

AMyGameMode::AMyGameMode()
{
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));

	if (PlayerPawnBPClass.Class != nullptr)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}

	static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerBPClass(
		TEXT("/Game/ThirdPerson/Blueprints/BP_MyPlayerController"));

	if (PlayerControllerBPClass.Class != nullptr)
	{
		PlayerControllerClass = PlayerControllerBPClass.Class;
	}

	PlayerStateClass = AMyPlayerState::StaticClass();
	GameStateClass = AMyGameState::StaticClass();
}

void AMyGameMode::BeginPlay()
{
	Super::BeginPlay();

	AMyGameState* MyGameState = GetGameState<AMyGameState>();
	if (MyGameState != nullptr)
	{
		MyGameState->SetRemainingSeconds(MatchSeconds);
	}

	GetWorldTimerManager().SetTimer(MatchTimerHandle, this, &AMyGameMode::TickMatchTime, 1.0f, true);
}

void AMyGameMode::TickMatchTime()
{
	AMyGameState* MyGameState = GetGameState<AMyGameState>();
	if (MyGameState == nullptr)
	{
		return;
	}

	const int32 Remaining = MyGameState->GetRemainingSeconds() - 1;
	MyGameState->SetRemainingSeconds(Remaining);

	if (Remaining <= 0)
	{
		GetWorldTimerManager().ClearTimer(MatchTimerHandle);
		PLOG(Warning, TEXT("Time over"));
	}
}

void AMyGameMode::PostLogin(APlayerController* NewPlayer)
{
	PLOG(Warning, TEXT("PostLogin Begin"));
	Super::PostLogin(NewPlayer);

	APawn* Pawn = NewPlayer->GetPawn();
	PLOG(Warning, TEXT("PostLogin End : %s"), Pawn != nullptr ? *Pawn->GetName() : TEXT("No Pawn"));
}

void AMyGameMode::RegisterCharacter(AMyCharacter* Character)
{
	if (Character != nullptr)
	{
		Character->OnCharacterDead.AddUObject(this, &AMyGameMode::OnCharacterDead);
	}
}

void AMyGameMode::OnCharacterDead(AController* Killer)
{
	if (bGameOver || Killer == nullptr)
	{
		return;
	}

	AMyPlayerState* KillerState = Killer->GetPlayerState<AMyPlayerState>();
	if (KillerState == nullptr)
	{
		return;
	}

	KillerState->AddKillScore();

	if (KillerState->GetKillScore() >= MaxKillScore)
	{
		EndGame(Killer, true);
	}
}

void AMyGameMode::HandlePlayerDefeated(APlayerController* PlayerController)
{
	if (bGameOver)
	{
		return;
	}

	EndGame(PlayerController, false);
}

void AMyGameMode::EndGame(AController* Controller, bool bWin)
{
	bGameOver = true;

	AMyPlayerController* MyController = Cast<AMyPlayerController>(Controller);
	if (MyController != nullptr)
	{
		MyController->ShowResult(bWin);
	}
}
