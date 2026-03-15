#pragma once
#include <windows.h>
#include <iostream>
#include <vector>

#define IOCTL_ATTACH          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_READ_MEMORY     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_GET_MODULE_BASE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_GET_PID         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_BATCH_READ      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x804, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_WRITE_MEMORY    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x805, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_PROTECT_MEMORY  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x806, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_ALLOC_MEMORY    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x807, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_FREE_MEMORY     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x808, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct _ATTACH_REQUEST { ULONG ProcessId; } ATTACH_REQUEST, *PATTACH_REQUEST;
typedef struct _MEMORY_READ_REQUEST { ULONG ProcessId; ULONGLONG TargetAddress; ULONGLONG BufferOut; ULONGLONG Size; } MEMORY_READ_REQUEST, *PMEMORY_READ_REQUEST;
typedef struct _MEMORY_WRITE_REQUEST { ULONG ProcessId; ULONGLONG TargetAddress; ULONGLONG BufferIn; ULONGLONG Size; } MEMORY_WRITE_REQUEST, *PMEMORY_WRITE_REQUEST;
typedef struct _MODULE_BASE_REQUEST { ULONG ProcessId; WCHAR ModuleName[256]; ULONGLONG BaseAddress; } MODULE_BASE_REQUEST, *PMODULE_BASE_REQUEST;
typedef struct _GET_PID_REQUEST { WCHAR ProcessName[256]; ULONG ProcessId; } GET_PID_REQUEST, *PGET_PID_REQUEST;
typedef struct _BATCH_READ_ITEM { ULONGLONG TargetAddress; ULONGLONG BufferOut; ULONGLONG Size; } BATCH_READ_ITEM, *PBATCH_READ_ITEM;
typedef struct _BATCH_READ_REQUEST { ULONG ProcessId; ULONG Count; BATCH_READ_ITEM Items[1]; } BATCH_READ_REQUEST, *PBATCH_READ_REQUEST;
typedef struct _MEMORY_PROTECT_REQUEST { ULONG ProcessId; ULONGLONG TargetAddress; ULONGLONG Size; ULONG NewProtection; ULONG OldProtection; } MEMORY_PROTECT_REQUEST, *PMEMORY_PROTECT_REQUEST;
typedef struct _MEMORY_ALLOC_REQUEST { ULONG ProcessId; ULONGLONG TargetAddress; ULONGLONG Size; ULONG AllocationType; ULONG Protect; } MEMORY_ALLOC_REQUEST, *PMEMORY_ALLOC_REQUEST;
typedef struct _MEMORY_FREE_REQUEST { ULONG ProcessId; ULONGLONG TargetAddress; ULONGLONG Size; ULONG FreeType; } MEMORY_FREE_REQUEST, *PMEMORY_FREE_REQUEST;

// HOOK İLETİŞİM PAKETİ
typedef struct _HOOK_COMM_PACKAGE {
    ULONG RequestCode;    // Örn: IOCTL_READ_MEMORY
    PVOID Buffer;         // Veri yapısının adresi (Örn: &MEMORY_READ_REQUEST)
    NTSTATUS Status;      // İşlem sonucu
    ULONG_PTR BytesIO;    // İşlenen boyut
} HOOK_COMM_PACKAGE, *PHOOK_COMM_PACKAGE;

class PilluxDriver {
private:
    HANDLE hDriver;
    ULONG targetPid;

public:
    PilluxDriver() : hDriver(INVALID_HANDLE_VALUE), targetPid(0) {}

    bool Connect() {
        hDriver = CreateFile(L"\\\\.\\PilluxDriver", GENERIC_READ | GENERIC_WRITE, 
                             FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        return hDriver != INVALID_HANDLE_VALUE;
    }

    void Disconnect() {
        if (hDriver != INVALID_HANDLE_VALUE) {
            CloseHandle(hDriver);
            hDriver = INVALID_HANDLE_VALUE;
        }
    }

    ULONG GetProcessIdByName(const wchar_t* processName) {
        GET_PID_REQUEST req = { 0 };
        wcscpy_s(req.ProcessName, processName);

        DWORD bytesReturned = 0;
        if (DeviceIoControl(hDriver, IOCTL_GET_PID, &req, sizeof(req), &req, sizeof(req), &bytesReturned, nullptr)) {
            targetPid = req.ProcessId;
            return targetPid;
        }
        return 0;
    }

    ULONGLONG GetModuleBase(const wchar_t* moduleName) {
        MODULE_BASE_REQUEST req = { 0 };
        req.ProcessId = targetPid;
        wcscpy_s(req.ModuleName, moduleName);

        DWORD bytesReturned = 0;
        if (DeviceIoControl(hDriver, IOCTL_GET_MODULE_BASE, &req, sizeof(req), &req, sizeof(req), &bytesReturned, nullptr)) {
            return req.BaseAddress;
        }
        return 0;
    }

    template <typename T>
    T Read(ULONGLONG address) {
        T buffer{};
        MEMORY_READ_REQUEST req = { 0 };
        req.ProcessId = targetPid;
        req.TargetAddress = address;
        req.BufferOut = (ULONGLONG)&buffer;
        req.Size = sizeof(T);

        DWORD bytesReturned = 0;
        DeviceIoControl(hDriver, IOCTL_READ_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytesReturned, nullptr);
        return buffer;
    }

    template <typename T>
    bool Write(ULONGLONG address, const T& value) {
        MEMORY_WRITE_REQUEST req = { 0 };
        req.ProcessId = targetPid;
        req.TargetAddress = address;
        req.BufferIn = (ULONGLONG)&value;
        req.Size = sizeof(T);

        DWORD bytesReturned = 0;
        return DeviceIoControl(hDriver, IOCTL_WRITE_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytesReturned, nullptr);
    }
    
    // Batch Read (Toplu Okuma) Example API
    bool BatchRead(std::vector<BATCH_READ_ITEM>& items) {
        if (items.empty()) return true;

        size_t requestSize = sizeof(BATCH_READ_REQUEST) + (items.size() - 1) * sizeof(BATCH_READ_ITEM);
        BATCH_READ_REQUEST* req = (BATCH_READ_REQUEST*)malloc(requestSize);
        if (!req) return false;

        req->ProcessId = targetPid;
        req->Count = (ULONG)items.size();
        for (size_t i = 0; i < items.size(); i++) {
            req->Items[i] = items[i];
        }

        DWORD bytesReturned = 0;
        bool result = DeviceIoControl(hDriver, IOCTL_BATCH_READ, req, (DWORD)requestSize, req, (DWORD)requestSize, &bytesReturned, nullptr);
        free(req);
        return result;
    }

    ULONGLONG Alloc(ULONGLONG size, ULONG protect = PAGE_EXECUTE_READWRITE) {
        MEMORY_ALLOC_REQUEST req = {0};
        req.ProcessId = targetPid;
        req.Size = size;
        req.AllocationType = MEM_COMMIT | MEM_RESERVE;
        req.Protect = protect;

        DWORD bytesReturned = 0;
        if (DeviceIoControl(hDriver, IOCTL_ALLOC_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytesReturned, nullptr)) {
            return req.TargetAddress;
        }
        return 0;
    }

    bool Free(ULONGLONG address) {
        MEMORY_FREE_REQUEST req = {0};
        req.ProcessId = targetPid;
        req.TargetAddress = address;
        req.Size = 0;
        req.FreeType = MEM_RELEASE;

        DWORD bytesReturned = 0;
        return DeviceIoControl(hDriver, IOCTL_FREE_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytesReturned, nullptr);
    }
};
