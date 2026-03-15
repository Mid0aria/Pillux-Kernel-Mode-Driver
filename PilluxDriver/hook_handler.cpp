#include "hook_handler.h"
#include "config.h"
#include "process.h"
#include "memory.h"

// WDK'daki yapılarla çakışmaması için kendi fonksiyon tipimizi tanımladık
typedef NTSTATUS(*PQUERY_INTERVAL_PROFILE)(ULONG, PULONG);

PVOID OriginalFunctionPointer = NULL;
PVOID* GlobalHalTable = NULL; // HalDispatchTable'ın dinamik adresini tutacak

static NTSTATUS HookCallback(ULONG MagicCode, PULONG PackageAddress) {
    if (MagicCode == PILLUX_MAGIC_CODE && PackageAddress != NULL) {

        PHOOK_COMM_PACKAGE package = (PHOOK_COMM_PACKAGE)PackageAddress;
        NTSTATUS status = STATUS_SUCCESS;
        ULONG_PTR bytesIO = 0;

        __try {
            switch (package->RequestCode) {
            case IOCTL_ATTACH:
                status = ProcessAttach((PATTACH_REQUEST)package->Buffer, &bytesIO);
                break;
            case IOCTL_GET_PID:
                status = ProcessGetPid((PGET_PID_REQUEST)package->Buffer, &bytesIO);
                break;
            case IOCTL_GET_MODULE_BASE:
                status = ProcessGetModuleBase((PMODULE_BASE_REQUEST)package->Buffer, &bytesIO);
                break;
            case IOCTL_READ_MEMORY:
                status = MemoryRead((PMEMORY_READ_REQUEST)package->Buffer, &bytesIO);
                break;
            case IOCTL_WRITE_MEMORY:
                status = MemoryWrite((PMEMORY_WRITE_REQUEST)package->Buffer, &bytesIO);
                break;
            case IOCTL_BATCH_READ:
                status = MemoryBatchRead((PBATCH_READ_REQUEST)package->Buffer,
                    (ULONG)(sizeof(BATCH_READ_REQUEST) + (sizeof(BATCH_READ_ITEM) * 64)), &bytesIO);
                break;
            case IOCTL_PROTECT_MEMORY:
                status = MemoryProtect((PMEMORY_PROTECT_REQUEST)package->Buffer, &bytesIO);
                break;
            case IOCTL_ALLOC_MEMORY:
                status = MemoryAlloc((PMEMORY_ALLOC_REQUEST)package->Buffer, &bytesIO);
                break;
            case IOCTL_FREE_MEMORY:
                status = MemoryFree((PMEMORY_FREE_REQUEST)package->Buffer, &bytesIO);
                break;
            default:
                status = STATUS_INVALID_DEVICE_REQUEST;
                break;
            }

            package->Status = status;
            package->BytesIO = bytesIO;
            return STATUS_SUCCESS;

        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return GetExceptionCode();
        }
    }

    if (OriginalFunctionPointer) {
        return ((PQUERY_INTERVAL_PROFILE)OriginalFunctionPointer)(MagicCode, PackageAddress);
    }

    return STATUS_SUCCESS;
}

NTSTATUS InitializeHiddenHook() {
    DbgPrintEx(0, 0, "[+] Pillux: Preparing Stealth Hook (Dynamic HalDispatchTable)...\n");

    // 1. İşletim sisteminden HalDispatchTable'ın gerçek hafıza adresini dinamik olarak çekiyoruz.
    UNICODE_STRING routineName;
    RtlInitUnicodeString(&routineName, L"HalDispatchTable");

    // Pointer dizisi olarak okuyabilmek için (PVOID*) türüne çeviriyoruz.
    GlobalHalTable = (PVOID*)MmGetSystemRoutineAddress(&routineName);

    if (!GlobalHalTable) {
        DbgPrintEx(0, 0, "[-] Pillux: Failed to find HalDispatchTable in memory!\n");
        return STATUS_UNSUCCESSFUL;
    }

    // 2. Tablonun 1. İndeksini (NtQueryIntervalProfile) kancalıyoruz.
    OriginalFunctionPointer = InterlockedExchangePointer((volatile PVOID*)&GlobalHalTable[1], (PVOID)HookCallback);

    if (OriginalFunctionPointer) {
        DbgPrintEx(0, 0, "[+] Pillux: Function Hooked Successfully!\n");
        return STATUS_SUCCESS;
    }

    DbgPrintEx(0, 0, "[-] Pillux: Failed to Hook (InterlockedExchangePointer failed)!\n");
    return STATUS_UNSUCCESSFUL;
}

VOID RemoveHiddenHook() {
    // Sürücü kapatılırken orijinal adresi geri koyuyoruz.
    if (OriginalFunctionPointer && GlobalHalTable) {
        InterlockedExchangePointer((volatile PVOID*)&GlobalHalTable[1], OriginalFunctionPointer);
    }
}