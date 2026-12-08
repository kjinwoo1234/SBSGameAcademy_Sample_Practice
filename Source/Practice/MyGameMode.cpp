#include "MyGameMode.h"
#include "Practice.h"
#include "MyCharacter.h"
#include "HealthComponent.h"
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
		AController* TopScorer = FindTopScorer();
		EndGame(TopScorer, TopScorer != nullptr);
	}
}

void AMyGameMode::PostLogin(APlayerController* NewPlayer)
{
	PLOG(Warning, TEXT("PostLogin Begin"));
	Super::PostLogin(NewPlayer);
	PLOG(Warning, TEXT("NetMode = %d, Players = %d"), static_cast<int32>(GetNetMode()), GetNumPlayers());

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
	if (bGameOver || PlayerController == nullptr)
	{
		return;
	}

	AMyPlayerController* MyController = Cast<AMyPlayerController>(PlayerController);
	if (MyController != nullptr)
	{
		MyController->Client_ShowResult(false);
	}

	if (!IsAnyPlayerAlive())
	{
		EndGame(nullptr, false);
	}
}

void AMyGameMode::EndGame(AController* Controller, bool bWin)
{
	if (bGameOver)
	{
		return;
	}

	bGameOver = true;
	GetWorldTimerManager().ClearTimer(MatchTimerHandle);

	APlayerState* Winner = nullptr;
	if (bWin && Controller != nullptr)
	{
		Winner = Controller->PlayerState;
	}

	AMyGameState* MyGameState = GetGameState<AMyGameState>();
	if (MyGameState != nullptr)
	{
		MyGameState->SetMatchResult(Winner);
	}
}

AController* AMyGameMode::FindTopScorer() const
{
	AController* TopController = nullptr;
	int32 TopScore = 0;
	bool bTie = false;

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		const AMyPlayerState* MyPlayerState = PlayerController != nullptr ? PlayerController->GetPlayerState<AMyPlayerState>() : nullptr;
		if (MyPlayerState == nullptr)
		{
			continue;
		}

		const int32 Score = MyPlayerState->GetKillScore();
		if (Score > TopScore)
		{
			TopScore = Score;
			TopController = PlayerController;
			bTie = false;
		}
		else if (Score == TopScore && Score > 0)
		{
			bTie = true;
		}
	}

	return bTie ? nullptr : TopController;
}

bool AMyGameMode::IsAnyPlayerAlive() const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		const AMyCharacter* MyCharacter = PlayerController != nullptr ? Cast<AMyCharacter>(PlayerController->GetPawn()) : nullptr;
		if (MyCharacter != nullptr && !MyCharacter->GetHealthComponent()->IsDead())
		{
			return true;
		}
	}

	return false;
}
