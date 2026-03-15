#include "memory.h"
#include "process.h"

// Güvenlik kontrolü yardımcı fonksiyonu
static BOOLEAN IsValidMemoryRange(ULONGLONG TargetAddress, ULONGLONG Size) {
    if (Size == 0 || Size > PAGE_SIZE_LIMIT || 
        TargetAddress < MIN_ADDRESS || TargetAddress >= MAX_ADDRESS ||
        (TargetAddress + Size) <= TargetAddress) {
        return FALSE;
    }
    return TRUE;
}

NTSTATUS MemoryRead(PMEMORY_READ_REQUEST Req, ULONG_PTR* BytesIO) {
    PEPROCESS targetProcess = NULL;
    NTSTATUS status = GetTargetProcess(Req->ProcessId, &targetProcess);
    if (!NT_SUCCESS(status)) return status;

    if (IsValidMemoryRange(Req->TargetAddress, Req->Size)) {
        SIZE_T bytesRead = 0;
        status = MmCopyVirtualMemory(targetProcess, (PVOID)Req->TargetAddress, PsGetCurrentProcess(), (PVOID)Req->BufferOut, Req->Size, KernelMode, &bytesRead);
        if (NT_SUCCESS(status)) *BytesIO = sizeof(MEMORY_READ_REQUEST);
    } else {
        status = STATUS_INVALID_PARAMETER;
    }

    ObDereferenceObject(targetProcess);
    return status;
}

NTSTATUS MemoryWrite(PMEMORY_WRITE_REQUEST Req, ULONG_PTR* BytesIO) {
    PEPROCESS targetProcess = NULL;
    NTSTATUS status = GetTargetProcess(Req->ProcessId, &targetProcess);
    if (!NT_SUCCESS(status)) return status;

    if (IsValidMemoryRange(Req->TargetAddress, Req->Size)) {
        SIZE_T bytesWritten = 0;
        status = MmCopyVirtualMemory(PsGetCurrentProcess(), (PVOID)Req->BufferIn, targetProcess, (PVOID)Req->TargetAddress, Req->Size, KernelMode, &bytesWritten);
        if (NT_SUCCESS(status)) *BytesIO = sizeof(MEMORY_WRITE_REQUEST);
    } else {
        status = STATUS_INVALID_PARAMETER;
    }

    ObDereferenceObject(targetProcess);
    return status;
}

NTSTATUS MemoryBatchRead(PBATCH_READ_REQUEST Req, ULONG InputSize, ULONG_PTR* BytesIO) {
    ULONG expectedSize = sizeof(BATCH_READ_REQUEST);
    //Overflowu engellemek için cast yapıldı
    if (Req->Count > 1) expectedSize += (Req->Count - 1) * (ULONG)sizeof(BATCH_READ_ITEM);

    if (InputSize < expectedSize || expectedSize < sizeof(BATCH_READ_REQUEST)) {
        return STATUS_INVALID_PARAMETER;
    }

    PEPROCESS targetProcess = NULL;
    NTSTATUS status = GetTargetProcess(Req->ProcessId, &targetProcess);
    if (!NT_SUCCESS(status)) return status;

    for (ULONG i = 0; i < Req->Count; i++) {
        PBATCH_READ_ITEM item = &Req->Items[i];
        if (IsValidMemoryRange(item->TargetAddress, item->Size)) {
            SIZE_T bytesRead = 0;
            MmCopyVirtualMemory(targetProcess, (PVOID)item->TargetAddress, PsGetCurrentProcess(), (PVOID)item->BufferOut, item->Size, KernelMode, &bytesRead);
        }
    }

    ObDereferenceObject(targetProcess);
    *BytesIO = expectedSize;
    return STATUS_SUCCESS;
}

NTSTATUS MemoryProtect(PMEMORY_PROTECT_REQUEST Req, ULONG_PTR* BytesIO) {
    PEPROCESS targetProcess = NULL;
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)Req->ProcessId, &targetProcess);
    if (!NT_SUCCESS(status)) return STATUS_NOT_FOUND;

    KAPC_STATE state;
    KeStackAttachProcess(targetProcess, &state);

    PVOID baseAddr = (PVOID)Req->TargetAddress;
    SIZE_T regionSize = (SIZE_T)Req->Size;
    ULONG oldProtect = 0;

    status = ZwProtectVirtualMemory(ZwCurrentProcess(), &baseAddr, &regionSize, Req->NewProtection, &oldProtect);
    if (NT_SUCCESS(status)) {
        Req->OldProtection = oldProtect;
        *BytesIO = sizeof(MEMORY_PROTECT_REQUEST);
    }

    KeUnstackDetachProcess(&state);
    ObDereferenceObject(targetProcess);
    return status;
}

NTSTATUS MemoryAlloc(PMEMORY_ALLOC_REQUEST Req, ULONG_PTR* BytesIO) {
    PEPROCESS targetProcess = NULL;
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)Req->ProcessId, &targetProcess);
    if (!NT_SUCCESS(status)) return STATUS_NOT_FOUND;

    KAPC_STATE state;
    KeStackAttachProcess(targetProcess, &state);

    PVOID baseAddr = (PVOID)Req->TargetAddress;
    SIZE_T regionSize = (SIZE_T)Req->Size;

    status = ZwAllocateVirtualMemory(ZwCurrentProcess(), &baseAddr, 0, &regionSize, Req->AllocationType, Req->Protect);
    if (NT_SUCCESS(status)) {
        Req->TargetAddress = (ULONGLONG)baseAddr;
        *BytesIO = sizeof(MEMORY_ALLOC_REQUEST);
    }

    KeUnstackDetachProcess(&state);
    ObDereferenceObject(targetProcess);
    return status;
}

NTSTATUS MemoryFree(PMEMORY_FREE_REQUEST Req, ULONG_PTR* BytesIO) {
    PEPROCESS targetProcess = NULL;
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)Req->ProcessId, &targetProcess);
    if (!NT_SUCCESS(status)) return STATUS_NOT_FOUND;

    KAPC_STATE state;
    KeStackAttachProcess(targetProcess, &state);

    PVOID baseAddr = (PVOID)Req->TargetAddress;
    SIZE_T regionSize = (SIZE_T)Req->Size;
    
    if (Req->FreeType == 0x8000) { // MEM_RELEASE
        regionSize = 0; 
    }

    status = ZwFreeVirtualMemory(ZwCurrentProcess(), &baseAddr, &regionSize, Req->FreeType);
    if (NT_SUCCESS(status)) *BytesIO = sizeof(MEMORY_FREE_REQUEST);

    KeUnstackDetachProcess(&state);
    ObDereferenceObject(targetProcess);
    return status;
}