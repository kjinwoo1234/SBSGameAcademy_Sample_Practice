#pragma once
#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(PracticeLog, Log, All);

#define PLOG_CALLINFO (FString(__FUNCTION__) + TEXT("(") + FString::FromInt(__LINE__) + TEXT(")"))
#define PLOG_S(Verbosity) UE_LOG(PracticeLog, Verbosity, TEXT("%s"), *PLOG_CALLINFO)
#define PLOG(Verbosity, Format, ...) UE_LOG(PracticeLog, Verbosity, TEXT("%s %s"), *PLOG_CALLINFO, *FString::Printf(Format, ##__VA_ARGS__))

#define ECC_Attack ECC_GameTraceChannel2
