#include "MyGameInstance.h"
#include "Practice.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"

void UMyGameInstance::Init()
{
	Super::Init();

	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
	if (Subsystem == nullptr)
	{
		PLOG(Error, TEXT("No online subsystem"));
		return;
	}

	PLOG(Warning, TEXT("Subsystem : %s"), *Subsystem->GetSubsystemName().ToString());

	SessionInterface = Subsystem->GetSessionInterface();
	if (SessionInterface.IsValid())
	{
		SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(this, &UMyGameInstance::OnCreateSessionComplete);
		SessionInterface->OnDestroySessionCompleteDelegates.AddUObject(this, &UMyGameInstance::OnDestroySessionComplete);
		SessionInterface->OnFindSessionsCompleteDelegates.AddUObject(this, &UMyGameInstance::OnFindSessionsComplete);
		SessionInterface->OnJoinSessionCompleteDelegates.AddUObject(this, &UMyGameInstance::OnJoinSessionComplete);
	}
}

void UMyGameInstance::PrintSessionLog(const FString& Message)
{
	PLOG(Warning, TEXT("%s"), *Message);

	if (GEngine != nullptr)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, Message);
	}

	OnLobbyStatusChanged.Broadcast(Message);
}

void UMyGameInstance::Host()
{
	if (!SessionInterface.IsValid())
	{
		return;
	}

	if (SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		PrintSessionLog(TEXT("Host: destroying old session"));
		SessionInterface->DestroySession(NAME_GameSession);
	}
	else
	{
		CreateSession();
	}
}

void UMyGameInstance::CreateSession()
{
	const bool bIsLan = (IOnlineSubsystem::Get()->GetSubsystemName() == TEXT("NULL"));

	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = bIsLan;
	Settings.NumPublicConnections = 4;
	Settings.bShouldAdvertise = true;
	Settings.bUsesPresence = true;
	Settings.bUseLobbiesIfAvailable = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bAllowJoinViaPresence = true;
	Settings.Set(FName(TEXT("ServerName")), FString(TEXT("My Room")),
		EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	PrintSessionLog(FString::Printf(TEXT("Host: creating session (LAN=%d)"), bIsLan));
	SessionInterface->CreateSession(0, NAME_GameSession, Settings);
}

void UMyGameInstance::OnDestroySessionComplete(FName SessionName, bool bSuccess)
{
	if (bSuccess)
	{
		CreateSession();
	}
}

void UMyGameInstance::OnCreateSessionComplete(FName SessionName, bool bSuccess)
{
	if (!bSuccess)
	{
		PrintSessionLog(TEXT("Host: CreateSession failed"));
		return;
	}

	PrintSessionLog(TEXT("Host: session created, opening game level"));
	GetWorld()->ServerTravel(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson?listen"));
}

void UMyGameInstance::RefreshServerList()
{
	if (!SessionInterface.IsValid())
	{
		return;
	}

	SessionSearch = MakeShareable(new FOnlineSessionSearch());
	SessionSearch->bIsLanQuery = (IOnlineSubsystem::Get()->GetSubsystemName() == TEXT("NULL"));
	SessionSearch->MaxSearchResults = 100;
	SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);

	ServerListText.Empty();
	PrintSessionLog(TEXT("Join: searching sessions"));
	SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
}

void UMyGameInstance::OnFindSessionsComplete(bool bSuccess)
{
	ServerListText.Empty();

	if (!bSuccess || !SessionSearch.IsValid())
	{
		PrintSessionLog(TEXT("Join: search failed"));
		return;
	}

	for (int32 Index = 0; Index < SessionSearch->SearchResults.Num(); ++Index)
	{
		const FOnlineSessionSearchResult& Result = SessionSearch->SearchResults[Index];

		FString ServerName;
		Result.Session.SessionSettings.Get(FName(TEXT("ServerName")), ServerName);

		const int32 MaxPlayers = Result.Session.SessionSettings.NumPublicConnections;
		const int32 CurrentPlayers = MaxPlayers - Result.Session.NumOpenPublicConnections;

		ServerListText += FString::Printf(TEXT("[%d] %s (%d/%d)\n"),
			Index, *ServerName, CurrentPlayers, MaxPlayers);
	}

	PrintSessionLog(FString::Printf(TEXT("Join: found %d session(s)"), SessionSearch->SearchResults.Num()));
}

void UMyGameInstance::Join(int32 Index)
{
	if (!SessionInterface.IsValid() || !SessionSearch.IsValid())
	{
		return;
	}

	if (!SessionSearch->SearchResults.IsValidIndex(Index))
	{
		return;
	}

	PrintSessionLog(FString::Printf(TEXT("Join: joining session %d"), Index));
	SessionInterface->JoinSession(0, NAME_GameSession, SessionSearch->SearchResults[Index]);
}

void UMyGameInstance::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (!SessionInterface.IsValid())
	{
		return;
	}

	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		PrintSessionLog(FString::Printf(TEXT("Join: JoinSession failed (%d)"), static_cast<int32>(Result)));
		return;
	}

	FString Address;
	if (!SessionInterface->GetResolvedConnectString(SessionName, Address))
	{
		PrintSessionLog(TEXT("Join: could not get connect string"));
		return;
	}

	PrintSessionLog(FString::Printf(TEXT("Join: traveling to %s"), *Address));

	APlayerController* PlayerController = GetFirstLocalPlayerController();
	if (PlayerController != nullptr)
	{
		PlayerController->ClientTravel(Address, ETravelType::TRAVEL_Absolute);
	}
}
