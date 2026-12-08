#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "MyGameInstance.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbyStatusChangedSignature, const FString&, Message);

UCLASS()
class PRACTICE_API UMyGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UFUNCTION(BlueprintCallable, Category = Session)
	void Host();

	UFUNCTION(BlueprintCallable, Category = Session)
	void RefreshServerList();

	UFUNCTION(BlueprintCallable, Category = Session)
	void Join(int32 Index);

	UPROPERTY(BlueprintAssignable, Category = Lobby)
	FOnLobbyStatusChangedSignature OnLobbyStatusChanged;

	UFUNCTION(BlueprintPure, Category = Lobby)
	FString GetServerListText() const { return ServerListText; }

private:
	void CreateSession();
	void PrintSessionLog(const FString& Message);

	void OnCreateSessionComplete(FName SessionName, bool bSuccess);
	void OnDestroySessionComplete(FName SessionName, bool bSuccess);
	void OnFindSessionsComplete(bool bSuccess);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	IOnlineSessionPtr SessionInterface;
	TSharedPtr<class FOnlineSessionSearch> SessionSearch;

	FString ServerListText;
};
