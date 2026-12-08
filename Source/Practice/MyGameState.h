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

private:
	UPROPERTY(Replicated)
	int32 RemainingSeconds = 0;
};
