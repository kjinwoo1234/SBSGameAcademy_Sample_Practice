#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

UCLASS()
class PRACTICE_API AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void PostInitializeComponents() override;

	void ShowResult(bool bWin);

	UFUNCTION(Client, Reliable)
	void Client_ShowResult(bool bWin);

	UFUNCTION(BlueprintCallable, Category = Match)
	void RequestRestart();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = UI)
	TSubclassOf<class UUserWidget> HudClass;

	UPROPERTY()
	class UUserWidget* HudWidget;

	UPROPERTY(EditDefaultsOnly, Category = UI)
	TSubclassOf<class UUserWidget> ResultWidgetClass;

	UPROPERTY()
	class UUserWidget* ResultWidget;
};
