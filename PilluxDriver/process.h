#pragma once
#include "globals.h"

NTSTATUS GetTargetProcess(ULONG ProcessId, PEPROCESS* OutProcess);
VOID ProcessCreateNotifyRoutine(HANDLE ParentId, HANDLE ProcessId, BOOLEAN Create);

NTSTATUS ProcessAttach(PATTACH_REQUEST Req, ULONG_PTR* BytesIO);
NTSTATUS ProcessGetPid(PGET_PID_REQUEST Req, ULONG_PTR* BytesIO);
NTSTATUS ProcessGetModuleBase(PMODULE_BASE_REQUEST Req, ULONG_PTR* BytesIO);