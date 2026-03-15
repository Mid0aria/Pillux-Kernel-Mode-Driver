# PilluxKernel (Advanced Hybrid Kernel-Mode Driver)

_🇹🇷 [Türkçe dokümantasyon için tıklayın (README_TR.md)](https://github.com/Mid0aria/Pillux-Kernel-Mode-Driver/blob/main/README_TR.md)_

**PilluxKernel** is an advanced driver (`.sys`) operating at **Ring 0 (Kernel-Mode)**, the highest privilege level in the Windows operating system. It is designed to read, write, and manipulate the memory of other applications (games, system processes).

The standout feature of this project is its **Hybrid Communication Architecture**. Before compiling the driver, you can switch between a standard mode for education/testing purposes and a **Stealth Hook** mode designed to bypass Anti-Cheat systems, simply by changing a single toggle in the configuration file.

---

## 📚 API & Documentation

To learn how to communicate with the driver from your User-Mode application (C++) and see code examples for Reading, Writing, and Batch operations, please refer to the API Documentation:
👉 **[PilluxKernel API & Communication Docs](https://github.com/Mid0aria/Pillux-Kernel-Mode-Driver/blob/main/API_DOCS.md)**

---

## 🧠 Why PilluxKernel? (Hybrid Architecture)

Standard user-mode APIs (`ReadProcessMemory`, `OpenProcess`) are instantly blocked by Anti-Cheat systems (Vanguard, EAC, BattlEye). Even if you move to the kernel level, creating a standard driver (`\Device\PilluxDriver`) allows Anti-Cheats to scan the Windows device list and catch you anyway.

PilluxKernel solves this problem with **Two Different Modes**:

1. **IOCTL Mode (`COMM_METHOD 1`):** The driver creates a visible device in the system. It compiles quickly and is very easy to test and debug. Ideal for games without kernel-level Anti-Cheats (e.g., CS2 VAC, Minecraft) and for educational/reverse engineering purposes.
2. **Stealth Hook Mode (`COMM_METHOD 2`):** The driver creates no name, device, or symbolic link in the system. It hides itself completely. It replaces function addresses inside a legitimate Windows driver (e.g., `win32k.sys` or `dxgkrnl.sys`) with its own hidden function (.data pointer hooking). Your cheat application appears to be communicating directly with Windows, not with a custom driver.

---

## 🌟 Highlighted Features

- **Ghost Process Finder (GET_PID):** Instead of standard methods, it secretly finds the game's PID by scanning the core lists of the operating system (`ZwQuerySystemInformation`).
- **High-Speed Batch Reading (BATCH_READ):** Reading 64 players one by one while creating a Radar or ESP freezes the system. PilluxKernel reads hundreds of addresses in a single kernel call, providing a 99% performance boost and zero FPS drops.
- **Smart Cache System:** If the game suddenly closes or crashes, the driver detects it and automatically prevents a system Blue Screen of Death (BSoD).
- **Memory Allocation and Code Injection (ALLOC/PROTECT):** Creates empty space and unlocks read-only memory areas so you can perform Manual Mapping (DLL Injection).

---

## 📁 Modular Code Structure

The project avoids the "everything in one file" logic and is professionally divided into modules:

- **`config.h`:** The heart of the driver. The configuration file where the communication method (IOCTL or HOOK) and the secret password (`MAGIC_CODE`) are defined.
- **`driver.cpp`:** The main entry point where the driver is loaded into Windows.
- **`hook_handler.cpp`:** The invisible Data Pointer Hook engine used to bypass Anti-Cheats.
- **`io_handler.cpp`:** The standard DeviceIoControl communication engine.
- **`memory.cpp` & `process.cpp`:** Isolated modules where reading, writing, PID finding, and allocation operations are performed.

---

## 🛠️ Setup and Compilation Guide

1. Open **Visual Studio 2019/2022** (C++ Desktop Development must be installed).
2. You must have the **Windows SDK** and **Windows Driver Kit (WDK)** installed on your system that matches your VS version.
3. Open the project and select **Release | x64** mode from the top.
4. Go to the `config.h` file and select the `COMM_METHOD` setting you need.
5. Click the **Build Solution** button. Result: `PilluxDriver.sys`.

---

## ⚙️ Running (Loading) the Driver

For security reasons, Windows does not allow unsigned drivers (not approved by Microsoft) to run. There are two ways to run this driver during development:

### Method 1: Test Mode (For Development Only)

If you put your computer in developer (Test) mode, you can run unsigned drivers.

1. Type `cmd` in the Start menu, right-click, and **Run as Administrator**.
2. Type `bcdedit /set testsigning on` and press Enter.
3. Restart the computer (It will say "Test Mode" in the bottom right corner).
4. You can start your `.sys` file using OSR Driver Loader or the Service Control (`sc create`) tool.

### Method 2: Using KDMapper (For Cheat Developers)

If your goal is to bypass cheat protections (EAC/BE), you cannot put the computer in Test Mode (Games won't launch). Instead, we illegally inject our own driver into RAM using old, vulnerable legitimate drivers from Intel/AMD.

- Build the **KDMapper** tool on [TheCruZ/kdmapper](https://github.com/TheCruZ/kdmapper/).
- You can start your driver invisibly with the command `kdmapper.exe PilluxDriver.sys`.

---

## ⚠️ Legal Disclaimer

This project is designed entirely as open-source for the purpose of understanding kernel-mode programming structures, education, reverse engineering research, and cybersecurity (penetration testing). If these codes are used in commercial cheat software in a way that violates the End User License Agreements (EULA/ToS) of games, all legal and hardware responsibilities (Account bans, Blue Screens) **belong to the user**.
