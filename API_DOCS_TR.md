# PilluxKernel Sürücüsü - API ve İletişim Dokümantasyonu

PilluxKernel, C++ ile yazdığınız User-Mode (kullanıcı alanı) programlarınızın (Hile menüsü, radar, analiz toolu vb.) Kernel ile konuşmasını sağlar.

Projeyi eşsiz kılan şey, iletişimi **iki farklı yolla** kurabilmenizdir. Kodunuzu yazmadan önce Kernel projenizdeki `config.h` dosyasında hangi ayarı seçtiğinizi bilmelisiniz.

---

## 🔌 1. İLETİŞİM METOTLARI

UserMode programınızın (C++) en başına öncelikle Kernel'deki ortak veri yapılarını (`shared.h`) eklemelisiniz.

### Metot 1: Standart IOCTL (COMM_METHOD 1)

Eğitim ve korumasız oyunlar içindir. Klasik `CreateFile` ve `DeviceIoControl` kullanılır.

```cpp
HANDLE hDriver = CreateFile(L"\\\\.\\PilluxDriver", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

// İstek göndermek için:
// DeviceIoControl(hDriver, IOCTL_READ_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr);
```

### Metot 2: Stealth Hook (COMM_METHOD 2) 🕵️‍♂️ Anti-Cheat Bypass

Bu modda `CreateFile` KULLANILMAZ! Sürücünüz cihaz oluşturmaz. Bunun yerine işletim sisteminin yasal bir fonksiyonuna kanca atar. Biz o fonksiyonu çağırıp, içine "Gizli Şifremizi" koyarak Kernel'e mesaj iletiriz.

```cpp
// Kernel'deki shared.h'dan gelen paket yapısı
typedef struct _HOOK_COMM_PACKAGE {
    ULONG MagicCode;
    ULONG RequestCode;
    PVOID Buffer;
    NTSTATUS Status;
    ULONG_PTR BytesIO;
} HOOK_COMM_PACKAGE, *PHOOK_COMM_PACKAGE;

// Örnek: Windows'un kancaladığımız yasal komutunu projemize dahil ediyoruz
// (Sürücüde hangi fonksiyonu kancaladıysanız burada onu çağırmalısınız)
extern "C" NTSTATUS NtQuerySystemInformation(PVOID SystemInformationClass, PVOID SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength);

// Hile programınızda kullanacağınız evrensel Gönderici Fonksiyon:
bool SendCommandToKernel(ULONG requestCode, void* requestStruct) {
    HOOK_COMM_PACKAGE package;
    package.MagicCode = 0x50494C4C; // PILLUX_MAGIC_CODE (config.h ile aynı olmalı)
    package.RequestCode = requestCode; // Örn: IOCTL_READ_MEMORY
    package.Buffer = requestStruct;    // Gerçek veri yapımız

    // Yasal komutun içine kendi zarfımızı saklayıp gönderiyoruz
    NtQuerySystemInformation(&package, nullptr, 0, nullptr);

    return (package.Status == 0); // STATUS_SUCCESS = 0
}
```

---

## 📖 2. API REFERANSI VE İSTEKLER

Aşağıdaki isteklerin tamamı (Struct'lar) hem IOCTL hem de HOOK modunda **birebir aynıdır**. Sadece Kernel'e ulaştırılma şekilleri (DeviceIoControl veya SendCommandToKernel) değişir.

_Örnekler **Stealth Hook** metoduna göre yazılmıştır._

### 1. İsme Göre PID Bulma (GET_PID - 0x803)

Anti-Cheat'in radarına girmeden oyunun kimlik numarasını (PID) bulur.

```cpp
GET_PID_REQUEST req = { 0 };
wcscpy_s(req.ProcessName, L"cs2.exe");

SendCommandToKernel(IOCTL_GET_PID, &req);
std::cout << "Oyunun PID'si: " << req.ProcessId << std::endl;
```

### 2. Sürücüyü Oyuna Bağlama (ATTACH - 0x800)

Performans (Cache) için oyunun PID'si bulunduktan sonra **1 kere** çağrılmalıdır.

```cpp
ATTACH_REQUEST req;
req.ProcessId = 1234; // Bulduğumuz PID
SendCommandToKernel(IOCTL_ATTACH, &req);
```

### 3. Modül Taban Adresi (GET_MODULE_BASE - 0x802)

Oyuna ait `.exe` veya `.dll` dosyalarının bellekteki başlangıç adresini (Base Address) bulur.

```cpp
MODULE_BASE_REQUEST req = { 0 };
req.ProcessId = 1234;
wcscpy_s(req.ModuleName, L"client.dll");

SendCommandToKernel(IOCTL_GET_MODULE_BASE, &req);
std::cout << "client.dll Adresi: 0x" << std::hex << req.BaseAddress << std::endl;
```

### 4. Hafıza Okuma (READ_MEMORY - 0x801)

Belirli bir adresten veri (can, kordinat) okur.

```cpp
int dusmanCani = 0;
MEMORY_READ_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0001234;
req.BufferOut = (ULONGLONG)&dusmanCani; // Veri bu değişkene yazılacak
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_READ_MEMORY, &req);
```

### 5. Hafıza Yazma (WRITE_MEMORY - 0x805)

Belirli bir adrese kendi verimizi yazar.

```cpp
int yeniMermi = 999;
MEMORY_WRITE_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0009999;
req.BufferIn = (ULONGLONG)&yeniMermi; // Bu değişkendeki veriyi alıp oyuna yazacak
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_WRITE_MEMORY, &req);
```

### 6. 🚀 Hız Aşırtma: Toplu Okuma (BATCH_READ - 0x804)

ESP/Radar yaparken saniyede binlerce okuma yapmak oyunu dondurur. Batch Read, birden fazla adresi tek bir Kernel isteğinde okumanızı sağlar.

```cpp
int okumaSayisi = 2; // Can ve Zırh
int can, zirh;

// Dinamik bellek tahsisi (Flexible Array struct yapısı için)
ULONG boyut = sizeof(BATCH_READ_REQUEST) + ((okumaSayisi - 1) * sizeof(BATCH_READ_ITEM));
PBATCH_READ_REQUEST req = (PBATCH_READ_REQUEST)malloc(boyut);

req->ProcessId = 1234;
req->Count = okumaSayisi;

// 1. Okuma İsteği
req->Items[0].TargetAddress = AdresCan;
req->Items[0].BufferOut = (ULONGLONG)&can;
req->Items[0].Size = sizeof(int);

// 2. Okuma İsteği
req->Items[1].TargetAddress = AdresZirh;
req->Items[1].BufferOut = (ULONGLONG)&zirh;
req->Items[1].Size = sizeof(int);

SendCommandToKernel(IOCTL_BATCH_READ, req);
free(req);
```

### 7. Bellek Tahsisi & Koruma Değiştirme (ALLOC / FREE / PROTECT)

Oyun içine gizlice kod enjekte etmek (Manual Code Injection) için kullanılır.

```cpp
// 1. OYUNDA BOŞ BİR ALAN YARAT (ALLOC)
MEMORY_ALLOC_REQUEST reqAlloc = {0};
reqAlloc.ProcessId = 1234;
reqAlloc.Size = 0x1000; // 4KB
reqAlloc.AllocationType = 0x3000; // MEM_COMMIT | MEM_RESERVE
reqAlloc.Protect = 0x40; // PAGE_EXECUTE_READWRITE
SendCommandToKernel(IOCTL_ALLOC_MEMORY, &reqAlloc);
// reqAlloc.TargetAddress içinde artık oyundaki boş alanımızın adresi var!

// 2. KORUMA DEĞİŞTİR (PROTECT - Örn: Salt Okunur .text alanını kır)
MEMORY_PROTECT_REQUEST reqProtect;
reqProtect.ProcessId = 1234;
reqProtect.TargetAddress = OyunKodAdresi;
reqProtect.Size = 0x100;
reqProtect.NewProtection = 0x40; // Çalıştırılabilir + Yazılabilir yap
SendCommandToKernel(IOCTL_PROTECT_MEMORY, &reqProtect);
```
