#include "MyGameState.h"
#include "Net/UnrealNetwork.h"
#include "MyPlayerState.h"

void AMyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMyGameState, RemainingSeconds);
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
