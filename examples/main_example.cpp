#include "driver_interface.h"

int main() {
    PilluxDriver driver;

    std::cout << "[+] Connecting to PilluxDriver..." << std::endl;
    if (!driver.Connect()) {
        std::cout << "[-] Failed to connect to driver. Make sure the driver is loaded!" << std::endl;
        return -1;
    }
    std::cout << "[+] Connected successfully." << std::endl;

    // Hedef ismi gizlice bul
    std::cout << "\n[*] Finding process 'notepad.exe' via Kernel..." << std::endl;
    ULONG pid = driver.GetProcessIdByName(L"notepad.exe");
    if (!pid) {
        std::cout << "[-] Could not find the target process." << std::endl;
        driver.Disconnect();
        return -1;
    }
    std::cout << "[+] Process found! PID: " << pid << std::endl;

    // Modül Taban adresini al
    ULONGLONG moduleBase = driver.GetModuleBase(L"notepad.exe");
    std::cout << "[+] notepad.exe base address is: 0x" << std::hex << moduleBase << std::dec << std::endl;

    // 1. ÖRNEK: Alan Tahsisi ve Text Yazma (Alloc ve Write)
    ULONGLONG allocatedMem = driver.Alloc(0x1000); // 4096 bytes tahsis edelim
    if (allocatedMem) {
        std::cout << "\n[+] Allocated memory in target at: 0x" << std::hex << allocatedMem << std::dec << std::endl;
        
        // Bu boş alana bir string yazalım
        const char textData[] = "Hello from Kernel Driver!";
        driver.Write<char[sizeof(textData)]>(allocatedMem, textData);

        // Şimdi okuyalım
        char result[sizeof(textData)] = {0};
        // driver.Read kullanarak okuma
        for (int i=0; i<sizeof(textData); i++) {
            result[i] = driver.Read<char>(allocatedMem + i);
        }
        std::cout << "[+] Read back text: " << result << std::endl;

        // İşi bitince hafızayı temizleyelim
        driver.Free(allocatedMem);
        std::cout << "[+] Freed memory successfully." << std::endl;
    }


    // 2. ÖRNEK: Toplu Hızlı Okuma (BATCH READ)
    std::cout << "\n[*] Demostrating BATCH_READ performance..." << std::endl;
    // Diyelim ki oyundaki oyuncuların x,y,z koordinatlarını okumak istiyoruz (hepsi ayrı adreslerde).
    struct Vector3 { float x,y,z; };
    Vector3 player1 = {0};
    Vector3 player2 = {0};
    int ammo = 0;

    std::vector<BATCH_READ_ITEM> items;
    
    // Farazi adresler yazıyoruz
    ULONGLONG player1Addr = moduleBase + 0x12345;
    ULONGLONG player2Addr = moduleBase + 0x54321;
    ULONGLONG ammoAddr    = moduleBase + 0x99999;

    BATCH_READ_ITEM i1 = { player1Addr, (ULONGLONG)&player1, sizeof(Vector3) };
    BATCH_READ_ITEM i2 = { player2Addr, (ULONGLONG)&player2, sizeof(Vector3) };
    BATCH_READ_ITEM i3 = { ammoAddr,    (ULONGLONG)&ammo,    sizeof(int) };

    items.push_back(i1);
    items.push_back(i2);
    items.push_back(i3);

    // Tek Kernel çağrısıyla 3 pointer'ı aynı anda okuyoruz
    if (driver.BatchRead(items)) {
        std::cout << "[+] Batch Read successful! (Note: Values will be 0/garbage as addresses are fake)" << std::endl;
    } else {
        std::cout << "[-] Batch Read failed." << std::endl;
    }

    driver.Disconnect();
    return 0;
}
