# PilluxKernel Sürücüsü (Gelişmiş Kernel-Mode Tanılama Sürücüsü)

**PilluxKernel**, Windows işletim sisteminin en yüksek ve hassas ayrıcalık düzeyi olan **Ring 0 (Kernel-Mode)** seviyesinde görev yapan gelişmiş bir modüldür (`.sys`). Diğer donanım aygıtlarını, sistem hizmetlerini veya kullanıcı modu uygulamalarını (Memory Research, Profiling ve Güvenlik Denetimi maksadıyla) analiz etmek, bellek kopyalamak ve sayfalarını manipüle etmek için mühendislik standartlarında tasarlanmıştır.

Bu projenin en büyük mühendislik özelliği, **Melez İletişim Mimarisine (Hybrid Communication Architecture)** sahip oluşudur. Kod yapısına dokunmadan sadece yapılandırma modunu değiştirerek projeyi standart analiz prosedürlerinde ya da rootkit/zararlı yazılım incelemelerinde kullanılan İleri Gizlilik (Stealth Mode) yapısında derleyebilirsiniz.

---

## 📚 API Kılavuzu & Kullanım Dokümantasyonu

Kullanıcı Modu (User-Mode C/C++) yazılımlarınızın bu gelişmiş çekirdek sürücüsü ile nasıl haberleşeceğini ve okuma/yazma/toplu süreç işlemlerinin fonksiyonel ayrıntılarını görmek için şu dokümantasyonu inceleyin:
👉 **[PilluxKernel API ve İletişim Dokümantasyonu](https://github.com/Mid0aria/Pillux-Kernel-Mode-Driver/blob/main/API_DOCS_TR.md)**

---

## 🧠 Neden PilluxKernel? (İkili Mod Mimarisi)

Zararlı yazılımlar (Malware/Rootkit) ve donanımsal koruma mekanizmaları, sıradan `ReadProcessMemory` veya `OpenProcess` gibi Win32 API çağrılarını denetim altında tutar veya bloke eder. Hatta standart yöntemlerle oluşturulmuş bir analiz sürücüsü bile (`\Device\PilluxDriver`), gelişmiş denetleme araçlarınca Object Manager veya sürücü listelerinden anında tespit edilip engellenebilir. 

PilluxKernel, sistem analistlerine ve tersine mühendislere şu **İki Güçlü Alternatifi** sunmaktadır:

1. **IOCTL Modu (`COMM_METHOD 1`):** Sürücü sistem üzerinde Object Manager içinde görünür ve yasal sembolik linkleri olan bir aygıt (`DeviceIoControl`) oluşturur. Hızlı derlenir ve hata ayıklaması (WinDbg vb.) son derece rahattır. Çekirdek engeli bulunmayan sıradan araştırmalar ve yazılımsal geliştirmeler (Testing/Debugging) için birincil tercihtir.
2. **Dinamik Yönlendirme ve Gizlilik Modu (`COMM_METHOD 2`):** Sürücü bir aygıt dosyası, simge veya cihaz ismi üretmez. Windows çekirdeğinin yasal servis çağrılarına (Örneğin .data pointer modifikasyonu ile işletim sistemi tablolarına) proaktif olarak dahil olur. Analiz ve izleme araçlarınız kendi geliştirdiğiniz bir sürücüye iletişim kuruyor gibi değil, doğrudan işletim sistemi komutu çağırıyormuş gibi davranarak maskelenir.

---

## 🌟 Teknik Özellikler ve Kazanımlar

- **Zırhlı Süreç Taraması (GET_PID):** Aktif işletim sistemi process'ini tespit etmek için klasik Toolhelp32 API'leri yerine Kernel objelerini (EPROCESS döngüleri ve `ZwQuerySystemInformation`) analiz eder.
- **Toplu Telemetri Transferi (BATCH_READ):** Performans profilleyicileri veya bellek izleyiciler, Kernel ile saniyede binlerce kez bağlantı kurduğunda ciddi performans kayıpları yaşanır. PilluxKernel, yüzlerce bellek adresindeki farklı verileri **tek bir Kernel çağrısında** (esnek yapılar yardımıyla) işleyerek müthiş bir I/O verimliliği sağlar.
- **Güvenli Mutex Eşzamanlılığı (Thread-Safe Cache):** İzlenen bir süreç aniden sonlandırıldığında veya hata verdiğinde (Örn: Segmentasyon Hatası), sürücü içerisindeki "FastMutex" kilit mekanizmaları sayesinde kernel-mode bellek kayıplarını sıfıra indirir, Windows BSoD (Mavi Ekran) senaryolarını engeller.
- **Sayfa Yönetimi ve Hafıza Enjekteleri (ALLOC/PROTECT):** Süreç alanlarına (VAD Tree üzerinden) dinamik bellek yerleşimi yapar, salt-okunur sayfaları yeniden yapılandırır; böylece DLL kod enjeksiyon analizlerini ve "Manual Mapping" konseptlerini donanımsal engel yaşamadan kurgulamanıza olanak verir.

---

## 📁 Saf ve Modüler Çekirdek Mimarisi

Spagetti kod yerine, PilluxDriver kurumsal standartlarda parçalara bölünmüştür ve açık bir şekilde genişletilebilir:

- **`config.h`:** Temel yapılandırmanın bulunduğu ana merkez. İletişim biçimi (IOCTL/HOOK modları) ve eşleşme güvenliği için `MAGIC_CODE` anahtarlarını barındırır.
- **`driver.cpp`:** Çekirdeğe başlangıç ve kapanış rutinlerinin `DriverEntry` / `UnloadDriver` aşamaları.
- **`hook_handler.cpp`:** Korumaları aşmak için geliştirilmiş dinamik veri (.data) yönlendirme yöneticisi.
- **`io_handler.cpp`:** Yasal IRP ve DeviceIoControl taleplerinin ele alındığı modül.
- **`memory.cpp` & `process.cpp`:** EPROCESS okumaları, hafıza denetimi (`MmCopyVirtualMemory` UserMode kısıtları dahil!), PEB ayrıştırma gibi güvenli ve Try/Except bloklarıyla desteklenmiş çekirdek rutini klasmanları.

---

## 🛠️ Kurulum ve Derleme Süreci

1. Sisteminizde **Visual Studio 2019/2022** (C++ Masaüstü Geliştirici paketi seçili olarak) açın.
2. Derleyicinize ve Windows yapısını uyumlu olan **Windows SDK** ve **Windows Driver Kit (WDK)** paketlerini kurduğunuzdan emin olun.
3. Çözüm (Solution) dosyasını başlattıktan sonra derleme hedefini **Release | x64** olarak seçin.
4. `config.h` dosyasına gidin ve iletişim türünü (COMM_METHOD) seçin.
5. "Çözümü Derle" tuşuna basın ve derleme hatası olmadığını görün. Çıktınız `PilluxDriver.sys` adlı binary olacaktır.

---

## ⚙️ İzole Modda Sürücüyü Başlatma

Microsoft güvenlik standartları gereği (DSE - Driver Signature Enforcement) işletim sistemi standart olarak dijital imzasız çekirdek kodlarının devreye girmesine engel olur. Araştırmanızı yapabilmek için iki opsiyon mevcuttur:

### Yöntem 1: Test Modu (Geliştirici Odaklı)

İmza doğrulamalarını OS bazında kapatmanızı sağlayan en güvenli Windows özelliğidir.

1. `cmd` veya `powershell` uygulamasını **Yönetici Olarak** başlatın.
2. `bcdedit /set testsigning on` komutunu girin.
3. Bilgisayarı yeniden başlatın (Ekranın sağ altında Test Mode simgesi olacaktır).
4. OSR Driver Loader aracıyla veya `sc create Pillux binPath= C:\PilluxDriver.sys type= kernel` CMD komutuyla süreci çalıştırabilirsiniz.

### Yöntem 2: Hafıza Yansıtıcıları - KDMapper (Zararlı Yazılım Simülasyonları İçin)

Eğer kapalı bir ağda Rootkit analizi veya anti-malware sistem testleri (Örn: EAC/Vanguard gibi sistem bileşenlerine tepkisiz davranış) geliştiriyorsanız Test Modu ortamınızı bozacaktır. Bu durumlarda dijital imzası olan ancak "Vulnerable" (açıklı) yasal bir sürücüyü aracı kullanarak driver'ı RAM üzerinden başlatabilirsiniz (Manual Mapping).

- Açık kaynaklı [TheCruZ/kdmapper](https://github.com/TheCruZ/kdmapper/) projesi ile derleme yapın.
- `kdmapper.exe PilluxDriver.sys` komutunu vererek sistem testlerini tamamen kapalı ve iz iz bırakmayan şekilde devreye sokabilirsiniz.

---

## ⚠️ Sorumluluk Beyanı

Bu depo, bilgi güvenliği akademisyenleri, yazılım mühendisleri ve Windows çekirdek (Kernel Mode) programlamasının mantığını anlamak isteyen geliştiriciler için **eğitim ve tersine mühendislik araç seti araştırmaları** odaklı hazırlanmıştır. Açık kaynak kodlarımızın telif ve kullanıcı sözleşmeleri lisanslarını (EULA/TOS) aşacak siber saldırı, kötü niyetli donanım müdahalesi veya diğer kapalı sistemlerde hile amaçlı ticari hedefler için kullanımdan doğacak tüm donanımsal arıza ve yasal ihlal sorumluluğu tamamen **kullanıcının şahsına aittir**.
