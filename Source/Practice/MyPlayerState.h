#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MyPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKillScoreChangedSignature, int32, NewScore);

UCLASS()
class PRACTICE_API AMyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	void AddKillScore();
	int32 GetKillScore() const { return KillScore; }

	virtual void Reset() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintAssignable, Category = Score)
	FOnKillScoreChangedSignature OnKillScoreChanged;

private:
	UFUNCTION()
	void OnRep_KillScore();

	UPROPERTY(ReplicatedUsing = OnRep_KillScore, VisibleInstanceOnly, BlueprintReadOnly, Category = Score, meta = (AllowPrivateAccess = "true"))
	int32 KillScore = 0;
};
