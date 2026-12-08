#include "MyGameState.h"
#include "Net/UnrealNetwork.h"
#include "MyPlayerState.h"
#include "MyPlayerController.h"

void AMyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMyGameState, RemainingSeconds);
	DOREPLIFETIME(AMyGameState, bMatchOver);
	DOREPLIFETIME(AMyGameState, WinnerState);
}

void AMyGameState::SetMatchResult(APlayerState* NewWinner)
{
	WinnerState = NewWinner;
	bMatchOver = true;

	// RepNotify는 서버에서 불리지 않으므로 호스트 화면을 위해 직접 부른다
	OnRep_MatchOver();
}

void AMyGameState::OnRep_MatchOver()
{
	AMyPlayerController* MyController = Cast<AMyPlayerController>(GetWorld()->GetFirstPlayerController());
	if (MyController == nullptr || !MyController->IsLocalController())
	{
		return;
	}

	const bool bWin = WinnerState != nullptr && WinnerState == MyController->PlayerState;
	MyController->ShowResult(bWin);
}

FString AMyGameState::GetScoreboardText() const
{
	TArray<const AMyPlayerState*> SortedStates;

	for (APlayerState* PlayerState : PlayerArray)
	{
		const AMyPlayerState* MyPlayerState = Cast<AMyPlayerState>(PlayerState);
		if (MyPlayerState != nullptr)
		{
			SortedStates.Add(MyPlayerState);
		}
	}

	SortedStates.Sort([](const AMyPlayerState& A, const AMyPlayerState& B)
	{
		return A.GetKillScore() > B.GetKillScore();
	});

	FString Result;
	for (const AMyPlayerState* MyPlayerState : SortedStates)
	{
		Result += FString::Printf(TEXT("%s : %d\n"),
			*MyPlayerState->GetPlayerName(), MyPlayerState->GetKillScore());
	}

	return Result;
}
