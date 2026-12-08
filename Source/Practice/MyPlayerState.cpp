#include "MyPlayerState.h"

void AMyPlayerState::AddKillScore()
{
	KillScore++;
}

void AMyPlayerState::Reset()
{
	Super::Reset();
	KillScore = 0;
}
