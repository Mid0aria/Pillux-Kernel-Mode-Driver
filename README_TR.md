# PilluxKernel (Advanced Hybrid Kernel-Mode Driver)

**PilluxKernel**, Windows işletim sisteminde en yüksek yetki seviyesi olan **Ring 0 (Kernel-Mode)** seviyesinde çalışan; diğer uygulamaların (oyunlar, sistem süreçleri) belleğini okumak, yazmak ve manipüle etmek için tasarlanmış gelişmiş bir sürücüdür (`.sys`).

Bu projenin en büyük özelliği **Hibrit (Melez) İletişim Mimarisine** sahip olmasıdır. Sürücüyü derlemeden önce yapılandırma dosyasından tek bir tuşla ister eğitim/test amaçlı standart moda, ister Anti-Cheat sistemlerini atlatmaya yönelik **Hayalet (Stealth Hook)** moduna geçirebilirsiniz.

---

## 🧠 Neden PilluxKernel? (Hibrit Mimari)

Standart user-mode API'leri (`ReadProcessMemory`, `OpenProcess`) Anti-Cheat sistemleri (Vanguard, EAC, BattlEye) tarafından anında engellenir. Kernel tarafına geçseniz bile, standart bir sürücü oluşturduğunuzda (`\Device\PilluxDriver`) Anti-Cheat'ler Windows aygıt listesini tarar ve sizi yine yakalar.

PilluxKernel bu sorunu **İki Farklı Mod** ile çözer:

1. **IOCTL Modu (`COMM_METHOD 1`):** Sürücü sistemde görünür bir aygıt oluşturur. Hızlı derlenir, test etmesi ve hata ayıklaması (debug) çok kolaydır. Anti-Cheat olmayan oyunlar (Örn: CS2 VAC, Minecraft) ve eğitim/tersine mühendislik için idealdir.
2. **Stealth Hook Modu (`COMM_METHOD 2`):** Sürücü sistemde hiçbir isim, aygıt veya sembolik link oluşturmaz. Kendini tamamen gizler. Windows'un yasal bir sürücüsünün (Örn: `win32k.sys` veya `dxgkrnl.sys`) içindeki fonksiyon adreslerini kendi gizli fonksiyonuyla değiştirir (.data pointer hooking). Hile programınız sürücüyle değil, doğrudan Windows ile konuşur gibi görünür.

---

## 🌟 Öne Çıkan Özellikler

- **Hayalet Process Bulucu (GET_PID):** Standart yöntemler yerine işletim sisteminin en temel listelerini (`ZwQuerySystemInformation`) tarayarak oyunun PID'sini gizlice bulur.
- **Toplu Yüksek Hızlı Okuma (BATCH_READ):** Radar veya ESP yaparken 64 oyuncuyu tek tek okumak sistemi dondurur. PilluxKernel, yüzlerce adresi tek bir kernel çağrısında okuyarak %99 performans artışı ve sıfır FPS düşüşü sağlar.
- **Akıllı Önbellek (Cache) Sistemi:** Oyun aniden kapansa veya çökse bile sürücü bunu algılar. Sistemin mavi ekran (BSoD) vermesini otomatik engeller.
- **Bellek Tahsisi ve Kod Enjeksiyonu (ALLOC/PROTECT):** Manual Mapping (DLL Enjeksiyonu) yapabilmeniz için boş alan yaratır ve salt-okunur bellek alanlarının kilidini açar.

---

## 📁 Modüler Kod Yapısı

Proje, "Her şey tek dosyada" mantığından kurtarılıp profesyonelce modüllere ayrılmıştır:

- **`config.h`:** Sürücünün kalbi. İletişim metodunun (IOCTL veya HOOK) ve gizli şifrenin (`MAGIC_CODE`) belirlendiği ayar dosyası.
- **`driver.cpp`:** Sürücünün Windows'a yüklendiği ana giriş (Entry) noktası.
- **`hook_handler.cpp`:** Anti-Cheat atlatmak için kullanılan görünmez Data Pointer Hook motoru.
- **`io_handler.cpp`:** Standart DeviceIoControl iletişim motoru.
- **`memory.cpp` & `process.cpp`:** Okuma, yazma, PID bulma ve tahsis işlemlerinin yapıldığı izole modüller.

---

## 🛠️ Kurulum ve Derleme Rehberi

1. **Visual Studio 2019/2022**'yi açın (C++ Masaüstü Geliştirme yüklü olmalı).
2. Sisteminizde VS sürümünüze uygun **Windows SDK** ve **Windows Driver Kit (WDK)** kurulu olmalıdır.
3. Projeyi açın, üstten **Release | x64** modunu seçin.
4. `config.h` dosyasına gidip ihtiyacınız olan `COMM_METHOD` ayarını seçin.
5. **Çözümü Derle** butonuna basın. Sonuç: `PilluxDriver.sys`.

---

## ⚙️ Sürücüyü Çalıştırma (Yükleme)

Windows, güvenlik gereği Microsoft tarafından onaylanmamış (imzasız) sürücülerin çalışmasına izin vermez. Geliştirme yaparken bu sürücüyü çalıştırmanın iki yolu vardır:

### Yöntem 1: Test Modu (Sadece Geliştirme İçin)

Bilgisayarınızı geliştirici (Test) moduna alırsanız imzasız sürücüleri çalıştırabilirsiniz.

1. Başlat menüsüne `cmd` yazın, sağ tıklayıp **Yönetici Olarak Çalıştırın**.
2. `bcdedit /set testsigning on` yazın ve Enter'a basın.
3. Bilgisayarı yeniden başlatın (Sağ altta "Test Modu" yazacaktır).
4. OSR Driver Loader veya Service Control (`sc create`) aracıyla `.sys` dosyanızı başlatabilirsiniz.

### Yöntem 2: KDMapper Kullanmak (Hile Geliştiricileri İçin)

Eğer amacınız hile korumalarını (EAC/BE) geçmekse, bilgisayarı Test Moduna alamazsınız (Oyunlar açılmaz). Bunun yerine Intel/AMD'nin eski, açık (vulnerable) bulunan yasal sürücülerini kullanarak kendi sürücümüzü RAM'e kaçak olarak enjekte ederiz.

- **KDMapper** aracını [TheCruZ/kdmapper](https://github.com/TheCruZ/kdmapper/) adresinden indirip derleyin.
- `kdmapper.exe PilluxDriver.sys` komutu ile sürücünüzü görünmez bir şekilde başlatabilirsiniz.

---

## ⚠️ Yasal Uyarı

Bu proje tamamen kernel mode programlama yapısını anlamak, eğitim, tersine mühendislik araştırmaları ve siber güvenlik (sızma testleri) maksadıyla açık kaynak olarak tasarlanmıştır. Bu kodların, oyunların Kullanıcı Sözleşmelerini (EULA/ToS) ihlal edecek şekilde ticari bir hile yazılımında kullanılması durumunda tüm hukuki ve donanımsal sorumluluk (Hesap yasaklanmaları, Mavi Ekranlar) **kullanıcıya aittir**.
