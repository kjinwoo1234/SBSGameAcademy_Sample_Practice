#include "MyPlayerState.h"
#include "Net/UnrealNetwork.h"

void AMyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMyPlayerState, KillScore);
}

void AMyPlayerState::AddKillScore()
{
	if (!HasAuthority())
	{
		return;
	}

	KillScore++;
	ForceNetUpdate();
	OnKillScoreChanged.Broadcast(KillScore);
}

void AMyPlayerState::Reset()
{
	Super::Reset();

	if (HasAuthority())
	{
		KillScore = 0;
		OnKillScoreChanged.Broadcast(KillScore);
	}
}

void AMyPlayerState::OnRep_KillScore()
{
	OnKillScoreChanged.Broadcast(KillScore);
}
