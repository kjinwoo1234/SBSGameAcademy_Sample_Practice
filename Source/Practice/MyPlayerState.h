#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MyPlayerState.generated.h"

UCLASS()
class PRACTICE_API AMyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	void AddKillScore();
	int32 GetKillScore() const { return KillScore; }

	virtual void Reset() override;

private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = Score, meta = (AllowPrivateAccess = "true"))
	int32 KillScore = 0;
};
