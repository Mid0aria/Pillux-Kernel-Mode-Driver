#pragma once

#include <ntifs.h>
#include "ntapi.h"
#include "shared.h"

extern PEPROCESS CachedProcess;
extern ULONG CachedPid;

#define PAGE_SIZE_LIMIT 0x1000000
#define MIN_ADDRESS 0x10000
#define MAX_ADDRESS 0x7FFFFFFFFFFF