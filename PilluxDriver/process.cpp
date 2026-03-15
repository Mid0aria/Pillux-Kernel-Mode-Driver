#pragma warning(disable: 4996)

#include "process.h"

PEPROCESS CachedProcess = NULL;
ULONG CachedPid = 0;

VOID ProcessCreateNotifyRoutine(HANDLE ParentId, HANDLE ProcessId, BOOLEAN Create) {
    UNREFERENCED_PARAMETER(ParentId);
    if (!Create) {
        ULONG exitedPid = (ULONG)(ULONG_PTR)ProcessId;
        if (CachedPid == exitedPid && CachedProcess != NULL) {
            ObDereferenceObject(CachedProcess);
            CachedProcess = NULL;
            CachedPid = 0;
        }
    }
}

NTSTATUS GetTargetProcess(ULONG ProcessId, PEPROCESS* OutProcess) {
    if (CachedProcess && CachedPid == ProcessId) {
        *OutProcess = CachedProcess;
        ObReferenceObject(*OutProcess);
        return STATUS_SUCCESS;
    }

    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)ProcessId, OutProcess);
    if (NT_SUCCESS(status)) {
        if (CachedProcess) {
            ObDereferenceObject(CachedProcess);
        }
        CachedProcess = *OutProcess;
        CachedPid = ProcessId;
        ObReferenceObject(CachedProcess); 
    }
    return status;
}

NTSTATUS ProcessAttach(PATTACH_REQUEST Req, ULONG_PTR* BytesIO) {
    PEPROCESS targetProcess = NULL;
    NTSTATUS status = GetTargetProcess(Req->ProcessId, &targetProcess);
    
    if (NT_SUCCESS(status)) {
        ObDereferenceObject(targetProcess); 
        *BytesIO = sizeof(ATTACH_REQUEST);
    }
    return status;
}

NTSTATUS ProcessGetModuleBase(PMODULE_BASE_REQUEST Req, ULONG_PTR* BytesIO) {
    Req->BaseAddress = 0;
    PEPROCESS targetProcess = NULL;
    
    NTSTATUS status = GetTargetProcess(Req->ProcessId, &targetProcess);
    if (!NT_SUCCESS(status)) return STATUS_NOT_FOUND;

    KAPC_STATE state;
    KeStackAttachProcess(targetProcess, &state);

    PVOID peb = PsGetProcessPeb(targetProcess);
    if (peb) {
        PPEB_LDR_DATA ldr = *(PPEB_LDR_DATA*)((PUCHAR)peb + 0x18);
        if (ldr) {
            PLIST_ENTRY head = &ldr->InLoadOrderModuleList;
            for (PLIST_ENTRY curr = head->Flink; curr != head && curr != NULL; curr = curr->Flink) {
                PLDR_DATA_TABLE_ENTRY entry = CONTAINING_RECORD(curr, LDR_DATA_TABLE_ENTRY, InLoadOrderLinks);
                if (entry->BaseDllName.Buffer) {
                    UNICODE_STRING reqName;
                    RtlInitUnicodeString(&reqName, Req->ModuleName);
                    if (RtlEqualUnicodeString(&entry->BaseDllName, &reqName, TRUE)) {
                        Req->BaseAddress = (ULONGLONG)entry->DllBase;
                        break;
                    }
                }
            }
        }
    }
    KeUnstackDetachProcess(&state);
    ObDereferenceObject(targetProcess);
    
    *BytesIO = sizeof(MODULE_BASE_REQUEST);
    return Req->BaseAddress ? STATUS_SUCCESS : STATUS_NOT_FOUND;
}

NTSTATUS ProcessGetPid(PGET_PID_REQUEST Req, ULONG_PTR* BytesIO) {
    Req->ProcessId = 0;
    ULONG returnLength = 0;
    
    ZwQuerySystemInformation(SystemProcessInformation, NULL, 0, &returnLength);
    if (returnLength == 0) return STATUS_NOT_FOUND;

    // lnt-arithmetic-overflow warný için boyut iþlemi SIZE_T olarak cast edildi
    SIZE_T poolSize = (SIZE_T)returnLength + 0x2000;
    PVOID bufferProcess = ExAllocatePoolWithTag(PagedPool, returnLength + poolSize, 'proc');
    if (!bufferProcess) return STATUS_INSUFFICIENT_RESOURCES;

    NTSTATUS status = ZwQuerySystemInformation(SystemProcessInformation, bufferProcess, returnLength + 0x2000, &returnLength);
    if (NT_SUCCESS(status)) {
        PSYSTEM_PROCESS_INFO pCurrent = (PSYSTEM_PROCESS_INFO)bufferProcess;
        UNICODE_STRING targetName;
        RtlInitUnicodeString(&targetName, Req->ProcessName);

        while (pCurrent) {
            if (pCurrent->ImageName.Buffer != NULL) {
                if (RtlCompareUnicodeString(&pCurrent->ImageName, &targetName, TRUE) == 0) {
                    Req->ProcessId = (ULONG)(ULONG_PTR)pCurrent->UniqueProcessId;
                    break;
                }
            }
            if (!pCurrent->NextEntryOffset) break;
            pCurrent = (PSYSTEM_PROCESS_INFO)((PUCHAR)pCurrent + pCurrent->NextEntryOffset);
        }
    }
    
    ExFreePoolWithTag(bufferProcess, 'proc');
    
    if (Req->ProcessId) {
        *BytesIO = sizeof(GET_PID_REQUEST);
        return STATUS_SUCCESS;
    }
    return STATUS_NOT_FOUND;
}