#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DamageVolume.generated.h"

UCLASS()
class PRACTICE_API ADamageVolume : public AActor
{
	GENERATED_BODY()

public:
	ADamageVolume();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere)
	class UBoxComponent* Box;

	UPROPERTY(EditAnywhere, Category = Damage)
	float Amount = 30.0f;

	UPROPERTY(EditAnywhere, Category = Damage)
	bool bIsHeal = false;
};
