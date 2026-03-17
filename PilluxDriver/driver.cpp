#include "globals.h"
#include "config.h"
#include "io_handler.h"
#include "hook_handler.h"
#include "process.h"

extern FAST_MUTEX ProcessCacheMutex;

UNICODE_STRING DeviceName = RTL_CONSTANT_STRING(L"\\Device\\PilluxDriver");
UNICODE_STRING SymLinkName = RTL_CONSTANT_STRING(L"\\DosDevices\\PilluxDriver");

static void UnloadDriver(PDRIVER_OBJECT DriverObject) {
    PsSetCreateProcessNotifyRoutine(ProcessCreateNotifyRoutine, TRUE); 
    
    ExAcquireFastMutex(&ProcessCacheMutex);
    if (CachedProcess) {
        ObDereferenceObject(CachedProcess);
        CachedProcess = NULL;
    }
    ExReleaseFastMutex(&ProcessCacheMutex);

#if COMM_METHOD == 1
    IoDeleteSymbolicLink(&SymLinkName);
    if (DriverObject && DriverObject->DeviceObject) {
        IoDeleteDevice(DriverObject->DeviceObject);
    }
    DbgPrintEx(0, 0, "[+] PilluxDriver (IOCTL) Unloaded\n");
#elif COMM_METHOD == 2
    RemoveHiddenHook();
    DbgPrintEx(0, 0, "[+] PilluxDriver (HOOK) Unloaded\n");
#endif
}

static NTSTATUS DriverMain(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    UNREFERENCED_PARAMETER(RegistryPath);
    DbgPrintEx(0, 0, "[+] PilluxDriver DriverMain Loading...\n");

    ExInitializeFastMutex(&ProcessCacheMutex);

    DriverObject->DriverUnload = UnloadDriver;
    PsSetCreateProcessNotifyRoutine(ProcessCreateNotifyRoutine, FALSE);

#if COMM_METHOD == 1
    // YÖNTEM 1: IOCTL
    PDEVICE_OBJECT deviceObject = NULL;
    NTSTATUS status = IoCreateDevice(DriverObject, 0, &DeviceName, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &deviceObject);

    if (!NT_SUCCESS(status)) return status;

    IoCreateSymbolicLink(&SymLinkName, &DeviceName);

    DriverObject->MajorFunction[IRP_MJ_CREATE] = CreateCloseClient;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = CreateCloseClient;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DeviceControl;

    deviceObject->Flags |= DO_BUFFERED_IO;
    deviceObject->Flags &= ~DO_DEVICE_INITIALIZING;
    
    DbgPrintEx(0, 0, "[+] PilluxDriver Loaded in IOCTL Mode!\n");
    return STATUS_SUCCESS;

#elif COMM_METHOD == 2
    // YÖNTEM 2: STEALTH HOOK
    NTSTATUS status = InitializeHiddenHook();
    
    if (NT_SUCCESS(status)) {
        DbgPrintEx(0, 0, "[+] PilluxDriver Loaded in STEALTH HOOK Mode!\n");
    }
    
    // KDMapper ile yüklerken DriverObject kullanılamayacağı için başarılı olsa bile STATUS_SUCCESS dönülür, Mapper sürücüyü silmez, memoryde bırakır.
    return status; 
#endif
}

extern "C" NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    UNREFERENCED_PARAMETER(DriverObject);
    UNREFERENCED_PARAMETER(RegistryPath);

    UNICODE_STRING drvName;
    RtlInitUnicodeString(&drvName, L"\\Driver\\PilluxDriver");
    return IoCreateDriver(&drvName, &DriverMain);
}