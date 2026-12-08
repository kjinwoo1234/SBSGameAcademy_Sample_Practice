#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MyGameState.generated.h"

UCLASS()
class PRACTICE_API AMyGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetRemainingSeconds(int32 NewSeconds) { RemainingSeconds = NewSeconds; }

	UFUNCTION(BlueprintPure, Category = Match)
	int32 GetRemainingSeconds() const { return RemainingSeconds; }

	UFUNCTION(BlueprintPure, Category = Score)
	FString GetScoreboardText() const;

	void SetMatchResult(APlayerState* NewWinner);

	UFUNCTION(BlueprintPure, Category = Match)
	bool IsMatchOver() const { return bMatchOver; }

	UFUNCTION(BlueprintPure, Category = Match)
	APlayerState* GetWinnerState() const { return WinnerState; }

private:
	UPROPERTY(Replicated)
	int32 RemainingSeconds = 0;

	UFUNCTION()
	void OnRep_MatchOver();

	UPROPERTY(ReplicatedUsing = OnRep_MatchOver)
	bool bMatchOver = false;

	UPROPERTY(Replicated)
	APlayerState* WinnerState = nullptr;
};
