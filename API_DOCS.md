# PilluxKernel Driver - API and Communication Documentation

PilluxKernel provides an advanced API structure that allows your User-Mode programs (system monitoring, diagnostics, performance analysis, and security auditing tools) to safely and swiftly communicate with high-privilege Kernel-Mode capabilities.

The core strength of the project lies in its **Hybrid Communication Architecture**. Before building the kernel driver, you can configure the communication method in `config.h` depending on the requirements of your analysis project.

---

## 🔌 1. COMMUNICATION METHODS

As a first step in developing your User-Mode tool (C/C++), you must include the (`shared.h`) file, which contains the common data structures used by the Kernel.

### Method 1: Standard IOCTL Communication (COMM_METHOD 1)

Designed for system-wide standard monitoring and debugging tasks. It establishes a legitimate device connection through `CreateFile` and `DeviceIoControl` APIs, using the universal IRP (I/O Request Packet) framework.

```cpp
HANDLE hDriver = CreateFile(L"\\\\.\\PilluxDriver", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

// To dispatch a request to the kernel (e.g., Memory Read):
// DeviceIoControl(hDriver, IOCTL_READ_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr);
```

### Method 2: Dynamic Function Redirection (COMM_METHOD 2) 🕵️‍♂️ Advanced Stealth

This mode DOES NOT utilize `CreateFile` or generate a visible device object. To minimize its footprint on the system, the driver hooks into NTAPI functions or system tables (such as .data pointer alterations). This approach is engineered to establish an isolated data path, preventing Kernel-level malware (e.g., Rootkits) from detecting your analytical tools.

```cpp
// Common package structure from your Kernel project (shared.h)
typedef struct _HOOK_COMM_PACKAGE {
    ULONG MagicCode;
    ULONG RequestCode;
    PVOID Buffer;
    NTSTATUS Status;
    ULONG_PTR BytesIO;
} HOOK_COMM_PACKAGE, *PHOOK_COMM_PACKAGE;

// Defining the system's masked legitimate command into the project
extern "C" NTSTATUS NtQuerySystemInformation(PVOID SystemInformationClass, PVOID SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength);

// The universal data broadcasting function running in User-Mode:
bool SendCommandToKernel(ULONG requestCode, void* requestStruct) {
    HOOK_COMM_PACKAGE package;
    package.MagicCode = 0x50494C4C; // PILLUX_MAGIC_CODE (must match the Driver's definition)
    package.RequestCode = requestCode; // i.e., IOCTL_READ_MEMORY
    package.Buffer = requestStruct;    // The data structure encompassing the request details

    // Inserting our bespoke communication envelope into a legitimate NT call
    NtQuerySystemInformation(&package, nullptr, 0, nullptr);

    return (package.Status == 0); // Check for STATUS_SUCCESS (0)
}
```

---

## 📖 2. API REFERENCE AND TRANSACTION REQUESTS

The Data Structures (Request Structs) detailed below are **structurally identical** for both IOCTL and Dynamic Redirection methodologies. The sole differentiating factor is the strategy employed to route the packet to the Kernel (`DeviceIoControl` vs `SendCommandToKernel`).

_The following code implementations reflect the conceptual framework of Advanced Stealth (Method 2)._

### 1. Acquiring System Process Identity (GET_PID - 0x803)

Retrieves the Process ID of the intended process securely by directly iterating through core Kernel-level tables (e.g., `ZwQuerySystemInformation` with SystemProcessInformation), bypassing standard Win32 API calls entirely.

```cpp
GET_PID_REQUEST req = { 0 };
wcscpy_s(req.ProcessName, L"target_process.exe");

SendCommandToKernel(IOCTL_GET_PID, &req);
std::cout << "PID of the target designated for analysis: " << req.ProcessId << std::endl;
```

### 2. Docking into the Process Context (ATTACH - 0x800)

Called **only once** following the resolution of the target PID. This procedure optimizes the throughput of background memory operations by securely caching a reference to the EPROCESS structure within the driver on a Thread-Safe basis.

```cpp
ATTACH_REQUEST req;
req.ProcessId = 1234; // The verified PID
SendCommandToKernel(IOCTL_ATTACH, &req);
```

### 3. Module Base Address Resolution (GET_MODULE_BASE - 0x802)

Uncovers the foundational memory address (Base Address) of a `.exe` payload or designated DLLs (like ntdll.dll) operating within the target application by probing the process's PEB (Process Environment Block).

```cpp
MODULE_BASE_REQUEST req = { 0 };
req.ProcessId = 1234;
wcscpy_s(req.ModuleName, L"target_module.dll");

SendCommandToKernel(IOCTL_GET_MODULE_BASE, &req);
std::cout << "Module Base Address: 0x" << std::hex << req.BaseAddress << std::endl;
```

### 4. Advanced Memory Acquisition (READ_MEMORY - 0x801)

Performs a reliable, robust copy operation at the kernel tier (`MmCopyVirtualMemory`) to ingest data from an allocated memory address, fortified against exceptions caused by virtual page faults.

```cpp
int analyticalData = 0;
MEMORY_READ_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0001234;
req.BufferOut = (ULONGLONG)&analyticalData;
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_READ_MEMORY, &req);
```

### 5. Memory Intervention and Write Action (WRITE_MEMORY - 0x805)

Writes specified payload/data directly into the virtual area of a target process through safe memory copying logic.

```cpp
int dataToModify = 999;
MEMORY_WRITE_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0009999;
req.BufferIn = (ULONGLONG)&dataToModify;
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_WRITE_MEMORY, &req);
```

### 6. 🚀 Telemetry Optimization: Bulk Read (BATCH_READ - 0x804)

Heavy I/O loads present a crucial bottleneck in analysis infrastructure and performance profiling tools. Breaching the Kernel boundary thousands of times per second results in devastating performance lag. `BATCH_READ` solves this by transferring data from numerous memory addresses during a single Kernel Context Switch, leveraging flexible array architectures.

```cpp
int totalOperations = 2; // Volume of separate memory spaces to read
int data1, data2;

// Flexible allocation dynamically sizing the memory layout
ULONG bufferSize = sizeof(BATCH_READ_REQUEST) + ((totalOperations - 1) * sizeof(BATCH_READ_ITEM));
PBATCH_READ_REQUEST req = (PBATCH_READ_REQUEST)malloc(bufferSize);

req->ProcessId = 1234;
req->Count = totalOperations;

// 1st Read Command Setup
req->Items[0].TargetAddress = Address1;
req->Items[0].BufferOut = (ULONGLONG)&data1;
req->Items[0].Size = sizeof(int);

// 2nd Read Command Setup
req->Items[1].TargetAddress = Address2;
req->Items[1].BufferOut = (ULONGLONG)&data2;
req->Items[1].Size = sizeof(int);

SendCommandToKernel(IOCTL_BATCH_READ, req);
free(req);
```

### 7. Virtual Allocation & Page Permission Adjustments (ALLOC / FREE / PROTECT)

Confers the capability to adjust and orchestrate virtual page properties to accommodate dynamic library research, reverse engineering modules, and purely in-memory alterations. Exceptionally well-suited for injecting analysis routines exclusively within specific target constraints.

```cpp
// 1. ALLOCATE NEW VIRTUAL MEMORY REGION WITHIN THE TARGET
MEMORY_ALLOC_REQUEST reqAlloc = {0};
reqAlloc.ProcessId = 1234;
reqAlloc.Size = 0x1000; // 4KB Page Capacity
reqAlloc.AllocationType = 0x3000; // MEM_COMMIT | MEM_RESERVE
reqAlloc.Protect = 0x40; // PAGE_EXECUTE_READWRITE attributes
SendCommandToKernel(IOCTL_ALLOC_MEMORY, &reqAlloc);
// The reqAlloc.TargetAddress structure will now carry the base address!

// 2. MODIFY REGION PERMISSIONS (VIRTUAL PROTECT - E.g.: Unlocking a Read-Only Segment)
MEMORY_PROTECT_REQUEST reqProtect;
reqProtect.ProcessId = 1234;
reqProtect.TargetAddress = ExecutionBlockAddress;
reqProtect.Size = 0x100;
reqProtect.NewProtection = 0x40; // Overrides the page into Executable + Writable (EXEC_READWRITE)
SendCommandToKernel(IOCTL_PROTECT_MEMORY, &reqProtect);
```
