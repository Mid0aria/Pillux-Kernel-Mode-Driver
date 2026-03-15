# PilluxKernel Driver - API and Communication Documentation

_🇹🇷 [Türkçe dokümantasyon için tıklayın (API_DOCS_TR.md)](https://github.com/Mid0aria/Pillux-Kernel-Mode-Driver/blob/main/API_DOCS_TR.md)_

PilluxKernel allows your User-Mode C++ programs (Cheat menus, radars, analysis tools, etc.) to communicate with the Kernel.

What makes this project unique is that you can establish communication in **two different ways**. Before writing your code, you must know which setting you selected in the `config.h` file of your Kernel project.

---

## 🔌 1. COMMUNICATION METHODS

First, you must include the common data structures from the Kernel (`shared.h`) at the top of your User-Mode program (C++).

### Method 1: Standard IOCTL (COMM_METHOD 1)

For educational purposes and unprotected games. Classic `CreateFile` and `DeviceIoControl` are used.

```cpp
HANDLE hDriver = CreateFile(L"\\\\.\\PilluxDriver", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

// To send a request:
// DeviceIoControl(hDriver, IOCTL_READ_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr);
```

### Method 2: Stealth Hook (COMM_METHOD 2) 🕵️‍♂️ Anti-Cheat Bypass

`CreateFile` is NOT USED in this mode! Your driver does not create a device. Instead, it hooks a legitimate function of the operating system. We call that function and pass our "Secret Code" inside it to send a message to the Kernel.

```cpp
// Package structure from shared.h in the Kernel
typedef struct _HOOK_COMM_PACKAGE {
    ULONG MagicCode;
    ULONG RequestCode;
    PVOID Buffer;
    NTSTATUS Status;
    ULONG_PTR BytesIO;
} HOOK_COMM_PACKAGE, *PHOOK_COMM_PACKAGE;

// Example: Including the legitimate Windows command we hooked into our project
// (You must call whichever function you hooked in the driver here)
extern "C" NTSTATUS NtQuerySystemInformation(PVOID SystemInformationClass, PVOID SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength);

// The universal Sender Function you will use in your cheat program:
bool SendCommandToKernel(ULONG requestCode, void* requestStruct) {
    HOOK_COMM_PACKAGE package;
    package.MagicCode = 0x50494C4C; // PILLUX_MAGIC_CODE (must match config.h)
    package.RequestCode = requestCode; // Ex: IOCTL_READ_MEMORY
    package.Buffer = requestStruct;    // Our actual data structure

    // We hide our envelope inside the legitimate command and send it
    NtQuerySystemInformation(&package, nullptr, 0, nullptr);

    return (package.Status == 0); // STATUS_SUCCESS = 0
}
```

---

## 📖 2. API REFERENCE AND REQUESTS

All of the requests (Structs) below are **exactly the same** in both IOCTL and HOOK modes. Only the way they are delivered to the Kernel (`DeviceIoControl` or `SendCommandToKernel`) changes.

_Examples are written based on the **Stealth Hook** method._

### 1. Find PID by Name (GET_PID - 0x803)

Finds the identity number (PID) of the game without entering the Anti-Cheat's radar.

```cpp
GET_PID_REQUEST req = { 0 };
wcscpy_s(req.ProcessName, L"cs2.exe");

SendCommandToKernel(IOCTL_GET_PID, &req);
std::cout << "Game PID: " << req.ProcessId << std::endl;
```

### 2. Attach Driver to Game (ATTACH - 0x800)

Must be called **only once** after the game's PID is found for performance (Cache) reasons.

```cpp
ATTACH_REQUEST req;
req.ProcessId = 1234; // The PID we found
SendCommandToKernel(IOCTL_ATTACH, &req);
```

### 3. Module Base Address (GET_MODULE_BASE - 0x802)

Finds the starting address (Base Address) of `.exe` or `.dll` files belonging to the game in memory.

```cpp
MODULE_BASE_REQUEST req = { 0 };
req.ProcessId = 1234;
wcscpy_s(req.ModuleName, L"client.dll");

SendCommandToKernel(IOCTL_GET_MODULE_BASE, &req);
std::cout << "client.dll Address: 0x" << std::hex << req.BaseAddress << std::endl;
```

### 4. Memory Read (READ_MEMORY - 0x801)

Reads data (health, coordinates) from a specific address.

```cpp
int enemyHealth = 0;
MEMORY_READ_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0001234;
req.BufferOut = (ULONGLONG)&enemyHealth; // Data will be written to this variable
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_READ_MEMORY, &req);
```

### 5. Memory Write (WRITE_MEMORY - 0x805)

Writes our own data to a specific address.

```cpp
int newAmmo = 999;
MEMORY_WRITE_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0009999;
req.BufferIn = (ULONGLONG)&newAmmo; // Takes data from this variable and writes to the game
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_WRITE_MEMORY, &req);
```

### 6. 🚀 Overclock: Batch Read (BATCH_READ - 0x804)

Making thousands of reads per second while building an ESP/Radar will freeze the game. Batch Read allows you to read multiple addresses in a single Kernel request.

```cpp
int readCount = 2; // Health and Armor
int health, armor;

// Dynamic memory allocation (For Flexible Array struct structure)
ULONG size = sizeof(BATCH_READ_REQUEST) + ((readCount - 1) * sizeof(BATCH_READ_ITEM));
PBATCH_READ_REQUEST req = (PBATCH_READ_REQUEST)malloc(size);

req->ProcessId = 1234;
req->Count = readCount;

// 1st Read Request
req->Items[0].TargetAddress = AddressHealth;
req->Items[0].BufferOut = (ULONGLONG)&health;
req->Items[0].Size = sizeof(int);

// 2nd Read Request
req->Items[1].TargetAddress = AddressArmor;
req->Items[1].BufferOut = (ULONGLONG)&armor;
req->Items[1].Size = sizeof(int);

SendCommandToKernel(IOCTL_BATCH_READ, req);
free(req);
```

### 7. Memory Allocation & Protection Change (ALLOC / FREE / PROTECT)

Used to secretly inject code into the game (Manual Code Injection).

```cpp
// 1. CREATE EMPTY SPACE IN THE GAME (ALLOC)
MEMORY_ALLOC_REQUEST reqAlloc = {0};
reqAlloc.ProcessId = 1234;
reqAlloc.Size = 0x1000; // 4KB
reqAlloc.AllocationType = 0x3000; // MEM_COMMIT | MEM_RESERVE
reqAlloc.Protect = 0x40; // PAGE_EXECUTE_READWRITE
SendCommandToKernel(IOCTL_ALLOC_MEMORY, &reqAlloc);
// reqAlloc.TargetAddress now contains the address of our empty space in the game!

// 2. CHANGE PROTECTION (PROTECT - Ex: Unlock Read-Only .text area)
MEMORY_PROTECT_REQUEST reqProtect;
reqProtect.ProcessId = 1234;
reqProtect.TargetAddress = GameCodeAddress;
reqProtect.Size = 0x100;
reqProtect.NewProtection = 0x40; // Make it Executable + Writable
SendCommandToKernel(IOCTL_PROTECT_MEMORY, &reqProtect);
```
