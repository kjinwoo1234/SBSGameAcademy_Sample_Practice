#pragma once
#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"

DECLARE_LOG_CATEGORY_EXTERN(PracticeLog, Log, All);

#define PLOG_CALLINFO (FString(__FUNCTION__) + TEXT("(") + FString::FromInt(__LINE__) + TEXT(")"))
#define PLOG_S(Verbosity) UE_LOG(PracticeLog, Verbosity, TEXT("%s"), *PLOG_CALLINFO)
#define PLOG(Verbosity, Format, ...) UE_LOG(PracticeLog, Verbosity, TEXT("%s %s"), *PLOG_CALLINFO, *FString::Printf(Format, ##__VA_ARGS__))


inline const TCHAR* GetNetModeText(ENetMode NetMode)
{
	switch (NetMode)
	{
	case NM_Standalone:
		return TEXT("Standalone");
	case NM_DedicatedServer:
		return TEXT("DedicatedServer");
	case NM_ListenServer:
		return TEXT("ListenServer");
	case NM_Client:
		return TEXT("Client");
	default:
		return TEXT("Unknown");
	}
}

#define ECC_Attack ECC_GameTraceChannel2
