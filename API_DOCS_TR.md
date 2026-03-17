# PilluxKernel Sürücüsü - API ve İletişim Dokümantasyonu

PilluxKernel, User-Mode (Kullanıcı Modu) uygulamalarınızın (sistem izleme, tanılama, performans analizi ve güvenlik denetimi araçları) yüksek ayrıcalıklı Kernel-Mode (Çekirdek Modu) yetenekleriyle güvenli ve hızlı bir şekilde iletişim kurmasını sağlayan gelişmiş bir API sunar.

Projenin temel gücü, **İkili İletişim Mimarisi (Hybrid Communication)** yapısından gelir. Çekirdek sürücüsünü derlemeden önce `config.h` içerisindeki iletişimi türünü projenizin ihtiyaçlarına göre belirleyebilirsiniz.

---

## 🔌 1. İLETİŞİM METOTLARI

User-Mode aracınızı (C/C++) geliştirirken ilk adım olarak Kernel içerisindeki ortak veri yapılarını barındıran (`shared.h`) dosyasını projenize dahil etmelisiniz.

### Metot 1: Standart IOCTL İletişimi (COMM_METHOD 1)

Sistem geneli standart izleme ve hata ayıklama (debugging) süreçleri içindir. Evrensel IRP (I/O Request Packet) yapısını kullanarak `CreateFile` ve `DeviceIoControl` fonksiyonları üzerinden yasal bir aygıt bağlantısı kurar.

```cpp
HANDLE hDriver = CreateFile(L"\\\\.\\PilluxDriver", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

// Çekirdeğe istek göndermek için (Örn: Bellek Okuma):
// DeviceIoControl(hDriver, IOCTL_READ_MEMORY, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr);
```

### Metot 2: Dinamik Fonksiyon Yönlendirme (COMM_METHOD 2) 🕵️‍♂️ İleri Düzey Gizlilik

Bu modda `CreateFile` veya görünür bir aygıt nesnesi KULLANILMAZ. Sürücü sistemdeki varlığını minimuma indirmek amacıyla NTAPI fonksiyonlarına veya sistem tablolarına kanca atar (.data pointer değişimi gibi). Bu yöntem, Kernel düzeyinde çalışan zararlı yazılımların (Rootkit) analiz aracınızı tespit etmesini engellemek ve izole bir veri yolu kurmak amacıyla tasarlanmıştır.

```cpp
// Kernel projenizden gelen ortak paket yapısı (shared.h)
typedef struct _HOOK_COMM_PACKAGE {
    ULONG MagicCode;
    ULONG RequestCode;
    PVOID Buffer;
    NTSTATUS Status;
    ULONG_PTR BytesIO;
} HOOK_COMM_PACKAGE, *PHOOK_COMM_PACKAGE;

// İşletim sisteminin maskelenmiş yasal komutunun projeye tanımlanması
extern "C" NTSTATUS NtQuerySystemInformation(PVOID SystemInformationClass, PVOID SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength);

// Kullanıcı modunda çalışan evrensel veri gönderim fonksiyonu:
bool SendCommandToKernel(ULONG requestCode, void* requestStruct) {
    HOOK_COMM_PACKAGE package;
    package.MagicCode = 0x50494C4C; // PILLUX_MAGIC_CODE (Sürücü ile aynı olmalı)
    package.RequestCode = requestCode; // Örn: IOCTL_READ_MEMORY
    package.Buffer = requestStruct;    // İsteğin detaylarını barındıran veri yapısı

    // Yasal NT çağrısı içerisine özel iletişim zarfımızın yerleştirilmesi
    NtQuerySystemInformation(&package, nullptr, 0, nullptr);

    return (package.Status == 0); // STATUS_SUCCESS (0) kontrolü
}
```

---

## 📖 2. API REFERANSI VE İŞLEM İSTEKLERİ

Aşağıda yer alan işlem tanımlamaları (Request Structs) hem IOCTL hem de Dinamik Yönlendirme modunda **yapısal olarak birebir aynıdır**. Değişen tek şey, paketin çekirdeğe iletilme stratejisidir (`DeviceIoControl` vs `SendCommandToKernel`).

_Örnek senaryolar, İleri Düzey Gizlilik (Metot 2) konseptine uygun olarak yazılmıştır._

### 1. Sistem Süreci Kimliği Edinme (GET_PID - 0x803)

Standart Win32 API çağrılarına dayanmadan, doğrudan Kernel seviyesindeki çekirdek tablolarını dolaşarak (Örn: `ZwQuerySystemInformation` SystemProcessInformation) hedef sürecin Process ID değerini güvenli bir şekilde elde eder.

```cpp
GET_PID_REQUEST req = { 0 };
wcscpy_s(req.ProcessName, L"hedef_surec.exe");

SendCommandToKernel(IOCTL_GET_PID, &req);
std::cout << "Analiz edilecek hedefin PID değeri: " << req.ProcessId << std::endl;
```

### 2. Süreç Bağlamına Kenetlenme (ATTACH - 0x800)

Arka plandaki bellek operasyonlarının verimini artırmak amacıyla, hedef PID bulunduktan sonra **sadece 1 kez** çağrılır. Bu işlem, Kernel üzerindeki EPROCESS yapısının referansını (Thread-Safe olarak) sürücü önbelleğine alır.

```cpp
ATTACH_REQUEST req;
req.ProcessId = 1234; // Doğrulanmış PID
SendCommandToKernel(IOCTL_ATTACH, &req);
```

### 3. Modül Taban Adresi Çözümleme (GET_MODULE_BASE - 0x802)

Hedef uygulamanın içerisine yüklenen `.exe` veya spesifik dll'lerin (örn: ntdll.dll) bellekteki başlangıç adresini (Base Address) sürecin PEB (Process Environment Block) tablosunu çözümleyerek bulur.

```cpp
MODULE_BASE_REQUEST req = { 0 };
req.ProcessId = 1234;
wcscpy_s(req.ModuleName, L"hedef_modul.dll");

SendCommandToKernel(IOCTL_GET_MODULE_BASE, &req);
std::cout << "Modül Başlangıç Adresi: 0x" << std::hex << req.BaseAddress << std::endl;
```

### 4. Gelişmiş Bellek Okuma (READ_MEMORY - 0x801)

Belirlenmiş bir bellek adresinden kernel seviyesinden güvenli kopyalama (`MmCopyVirtualMemory`) yaparak verileri sisteme çeker. Sanal bellek sayfası çökmelerine karşı izoledir.

```cpp
int analizVerisi = 0;
MEMORY_READ_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0001234;
req.BufferOut = (ULONGLONG)&analizVerisi;
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_READ_MEMORY, &req);
```

### 5. Hafıza Müdahalesi ve Yazım (WRITE_MEMORY - 0x805)

Hedef sürecin sanal bellek alanına, yine güvenli bir sanal bellek kopyalama işlemi ile istenen veriyi/yapıyı yazar.

```cpp
int degistirilecekVeri = 999;
MEMORY_WRITE_REQUEST req;
req.ProcessId = 1234;
req.TargetAddress = 0x7FF0009999;
req.BufferIn = (ULONGLONG)&degistirilecekVeri;
req.Size = sizeof(int);

SendCommandToKernel(IOCTL_WRITE_MEMORY, &req);
```

### 6. 🚀 Telemetri Optimizasyonu: Toplu Okuma (BATCH_READ - 0x804)

Analiz araçları ve performans profilleme sistemlerinin en büyük sorunu I/O dar boğazıdır. Saniyede binlerce kez Kernel sınırlarını geçmek performans sarsıntılarına neden olur. `BATCH_READ`, birden fazla farklı adresi, esnek array (flexible array) mimarisi yardımıyla tek bir Kernel dönüşünde (Context Switch) okumanızı sağlar.

```cpp
int islemSayisi = 2; // Okunacak farklı bellek adreslerinin sayısı
int veri1, veri2;

// Flexible Array için dinamik boyutlandırma
ULONG boyut = sizeof(BATCH_READ_REQUEST) + ((islemSayisi - 1) * sizeof(BATCH_READ_ITEM));
PBATCH_READ_REQUEST req = (PBATCH_READ_REQUEST)malloc(boyut);

req->ProcessId = 1234;
req->Count = islemSayisi;

// 1. Okuma Komutu
req->Items[0].TargetAddress = Adres1;
req->Items[0].BufferOut = (ULONGLONG)&veri1;
req->Items[0].Size = sizeof(int);

// 2. Okuma Komutu
req->Items[1].TargetAddress = Adres2;
req->Items[1].BufferOut = (ULONGLONG)&veri2;
req->Items[1].Size = sizeof(int);

SendCommandToKernel(IOCTL_BATCH_READ, req);
free(req);
```

### 7. Sanal Bellek Tahsisi & Sayfa Koruması Manipülasyonu (ALLOC / FREE / PROTECT)

Dinamik kütüphane incelemesi, tersine mühendislik araçları ve bellek içi modifikasyonlar için sanal sayfalarla oynama imkanı tanır. Kendi analiz rutinlerinizi hedef sürecin içerisine yerleştirmek için idealdir.

```cpp
// 1. HEDEF İÇİNDE YENİ BELLEK ALANI OLUŞTURMA (VIRTUAL ALLOCATE)
MEMORY_ALLOC_REQUEST reqAlloc = {0};
reqAlloc.ProcessId = 1234;
reqAlloc.Size = 0x1000; // 4KB Sayfa
reqAlloc.AllocationType = 0x3000; // MEM_COMMIT | MEM_RESERVE
reqAlloc.Protect = 0x40; // PAGE_EXECUTE_READWRITE
SendCommandToKernel(IOCTL_ALLOC_MEMORY, &reqAlloc);
// İşlem sonrası reqAlloc.TargetAddress yeni alanın taban adresini barındır!

// 2. BELLEK ALANI KORUMA DEĞİŞTİRME (VIRTUAL PROTECT - Örn: Salt Okunur Sayfayı Kırma)
MEMORY_PROTECT_REQUEST reqProtect;
reqProtect.ProcessId = 1234;
reqProtect.TargetAddress = KodBloguAdresi;
reqProtect.Size = 0x100;
reqProtect.NewProtection = 0x40; // Sayfayı Yürütülebilir + Yazılabilir (EXEC_READWRITE) yap
SendCommandToKernel(IOCTL_PROTECT_MEMORY, &reqProtect);
```
