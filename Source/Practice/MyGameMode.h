#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MyGameMode.generated.h"

UCLASS()
class PRACTICE_API AMyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMyGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;

	void RegisterCharacter(class AMyCharacter* Character);
	void HandlePlayerDefeated(APlayerController* PlayerController);

protected:
	virtual void BeginPlay() override;

private:
	void OnCharacterDead(AController* Killer);
	void EndGame(AController* Controller, bool bWin);
	AController* FindTopScorer() const;
	bool IsAnyPlayerAlive() const;

	UPROPERTY(EditAnywhere, Category = Rule)
	int32 MaxKillScore = 10;

	bool bGameOver = false;

	void TickMatchTime();

	FTimerHandle MatchTimerHandle;

	UPROPERTY(EditAnywhere, Category = Rule)
	int32 MatchSeconds = 120;
};
