# PilluxKernel (Advanced Kernel-Mode Diagnostic Driver)

_🇹🇷 [Türkçe dokümantasyon için tıklayın (README_TR.md)](https://github.com/Mid0aria/Pillux-Kernel-Mode-Driver/blob/main/README_TR.md)_

**PilluxKernel** is a highly capable kernel component (`.sys`) operating at **Ring 0 (Kernel-Mode)**, the highest privilege level within the Windows operating system architecture. It is strictly engineered for analyzing, memory mapping, and manipulating other hardware drivers, system services, or user-mode applications for Memory Research, System Profiling, and Security Auditing purposes.

The standout engineering feature of this project is its **Hybrid Communication Architecture**. Without altering core source files, simply toggling a configuration mode during build time compiles the driver either for standard analysis workflows or for use in Advanced Stealth Mode—applicable for rootkit detection or malware behavioral studies.

---

## 📚 API Guide & Documentation

To examine functional details and see how your User-Mode software (C/C++) interacts seamlessly with this advanced kernel driver relating to reading, writing, and executing bulk telemetry, please refer to the dedicated documentation:
👉 **[PilluxKernel API & Communication Docs](https://github.com/Mid0aria/Pillux-Kernel-Mode-Driver/blob/main/API_DOCS.md)**

---

## 🧠 Why PilluxKernel? (Dual-Mode Architecture)

Malware applications, Rootkits, and systemic protection mechanisms often block or govern routine Win32 API calls like `ReadProcessMemory` or `OpenProcess`. Furthermore, an actively visible diagnostic driver compiled through standard methods (`\Device\PilluxDriver`) is vulnerable to immediate detection from advanced systemic scanners checking the Object Manager or parsing kernel namespaces.

PilluxKernel presents system analysts and reverse engineers with **Two Powerful Alternatives**:

1. **IOCTL Mode (`COMM_METHOD 1`):** The driver instantiates a traditional `DeviceIoControl` listener visible in the system Object Manager accompanied by legal symbolic links. It offers incredibly fast compilation times and straightforward debugging pipelines (e.g., using WinDbg). This serves as the primary choice for standard, unencumbered research and general logic verification phases.
2. **Dynamic Redirection & Stealth Mode (`COMM_METHOD 2`):** The driver bypasses device object creation completely, forming no system links or icons. It intercepts and ties into normal operational streams of the Windows NT kernel (e.g., system table overrides via .data pointer manipulation). From an analytical endpoint, tracking software assumes it talks inherently with native Windows commands rather than interfacing with a third-party driver subsystem, successfully masking the driver's footprint.

---

## 🌟 Technical Capabilities & Features

- **Armored Process Scanning (GET_PID):** Eschewing traditional Toolhelp32 mechanisms, it traverses native Kernel structural parameters (like EPROCESS loops and `ZwQuerySystemInformation` responses) to pin down an active Operating System process reliably.
- **Bulk Telemetry Transfer (BATCH_READ):** Connecting with the Kernel layer thousands of times per second degrades CPU time severely, hampering memory profilers and trackers. PilluxKernel mitigates latency drastically, consolidating thousands of disparate data streams belonging to discrete memory spaces into a **single Kernel call block** through adaptable array management to furnish uncompromised I/O efficiency.
- **Secure Mutex Synchronization (Thread-Safe Cache):** If an analyzed process abruptly terminates or runs into an unhandled state (i.e. Segmentation Fault), PilluxKernel employs strictly managed "FastMutex" locks. This limits any possibility of trailing kernel-mode pointers or Memory Leaks, actively preventing Windows system crashing (BSoD conditions).
- **Page Management and Dynamic Insertion (ALLOC/PROTECT):** Organizes and places memory sections immediately within target domains (handling VAD Tree manipulations) whilst restructuring the read-only or NX-protections of pages. Excellent for designing DLL injection strategies or studying Manual Mapping concepts unimpeded by architectural interference.

---

## 📁 Clean and Modular Source Structure

Steering clear from confusing, single-file "spaghetti" setups, PilluxDriver is structurally segregated corresponding to enterprise architectural standards, assuring clear scalability:

- **`config.h`:** The nucleus of build configurations. Declares operational communication mechanisms (IOCTL/HOOK states) and manages `MAGIC_CODE` verifications for synchronization payloads.
- **`driver.cpp`:** Governs start and shutdown lifecycle elements mapping `DriverEntry` / `UnloadDriver` procedures into Windows.
- **`hook_handler.cpp`:** Directs payload redirections and overrides using advanced (.data) masking techniques for protected states.
- **`io_handler.cpp`:** Orchestrates and administers incoming, compliant device IRP requests handling standardized interface control commands.
- **`memory.cpp` & `process.cpp`:** Fundamental pillars encapsulating core EPROCESS iterations, highly protected boundary constraints regarding kernel limits (incorporating UserMode filters on `MmCopyVirtualMemory`), safely layered behind PEB resolutions via internal Try/Except logical blocks.

---

## 🛠️ Build and Compilation Sequence

1. Launch **Visual Studio 2019/2022** on your deployment rig, ensuring the underlying components encompass the *Desktop development with C++* suite.
2. Verify the installation of matching **Windows SDK** and **Windows Driver Kit (WDK)** libraries compliant with both your operating system footprint and your specific VS platform setup.
3. Access the Project workspace, ensuring the target execution states **Release | x64**.
4. Delve into the `config.h` parameter sheet and denote your envisioned configuration (COMM_METHOD).
5. Compile via "Build Solution". If errors are non-existent, `PilluxDriver.sys` will emerge.

---

## ⚙️ Initializing and Deploying Isolated Executables

Following broad security practices applied by Microsoft (e.g. DSE - Driver Signature Enforcement), modern versions of Windows natively restrict unverified (lacking digital signatures) kernel operations. There remain two distinct procedures tailored towards specific research scenarios:

### Method 1: Test Mode Deployment (Developer Centric)

The optimal capability, inherently supported by Microsoft allowing comprehensive analysis unburdened by active signature checking structures.

1. Trigger a command interface (`cmd` or `powershell`) with **Administrator Rights**.
2. Supply and execute `bcdedit /set testsigning on`.
3. Recharge/Restart the computer (Verify by identifying the Test Mode watermark nestled in the bottom-right corner).
4. Utilize tools like the OSR Driver Loader or engage execution directly leveraging `sc create Pillux binPath= C:\PilluxDriver.sys type= kernel` parameters.

### Method 2: In-Memory Reflective Mapping - KDMapper (Malware Simulation Tasks)

If operating an environment simulating Rootkit behaviors or requiring stealth mapping to evade generalized systemic interference checks (testing components inherently hostile/reacting natively to Test Mode anomalies like strict hardware level ring defenses), leveraging a Test build contradicts goal parameters. A compliant mechanism uses existing components flagged with "Vulnerabilities", acting as loaders allowing direct allocation into Ring 0.

- Obtain and locally assemble the open-source repository tool [TheCruZ/kdmapper](https://github.com/TheCruZ/kdmapper/).
- Input runtime directives to quietly load parameters reflecting directly into the RAM executing: `kdmapper.exe PilluxDriver.sys`.

---

## ⚠️ Legal Awareness and Disclaimer

This repository aims to cater to academic researchers tracing information security protocols, computer science engineers, and developers dedicated towards unraveling the theoretical nature behind Windows kernel logic layers. Provided entirely as an open-source educational suite alongside research-heavy Reverse Engineering toolsets. Assuming control with the explicit goal to deploy these repositories maliciously to intercept commercial targets, disrupt licensed applications, inject disruptive logic routines, or breach defined network agreements / End User Licensing terms completely unshields any user from impending liability. Operational issues originating from mismanaged compilations extending into hardware damage, platform BSoDs, or direct legal punitive outcomes rest entirely as **the sole responsibility of the user**.
