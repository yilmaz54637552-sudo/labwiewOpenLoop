# STM32F407 & LabVIEW Açık Çevrim Step Motor Kontrol Sistemi

![MCU](https://img.shields.io/badge/MCU-STM32F407G--DISC1-03234B?logo=stmicroelectronics&logoColor=white)
![Language](https://img.shields.io/badge/Language-C%20(HAL%20%2F%20LL)-00599C?logo=c&logoColor=white)
![Interface](https://img.shields.io/badge/USB-CDC%20Virtual%20COM%20Port-blue)
![GUI](https://img.shields.io/badge/GUI-LabVIEW%20(NI--VISA)-FFDB00?logoColor=black)
![Motor](https://img.shields.io/badge/Motor-28BYJ--48%20%2F%20ULN2003A-green)

**STM32F407G-DISC1** geliştirme kartı ve **LabVIEW** arayüzü kullanılarak geliştirilmiş, açık çevrim **28BYJ-48** step motor kontrol projesidir. Sistem, **CN5 Micro-USB (USB CDC Virtual COM Port)** üzerinden PC'den gönderilen tek baytlık ASCII komutlarıyla (`'1'`–`'6'`) ve aynı zamanda kart üzerindeki dahili pull-up'lı fiziksel `GPIOC` butonlarıyla kontrol edilebilir.

---

## Temel Özellikler

* **Çift Kontrol Kaynağı:** LabVIEW (`NI-VISA`) üzerinden seri haberleşme ile uzaktan kontrol ve `GPIOC` üzerindeki fiziksel butonlarla doğrudan kontrol.
* **Engellemesiz (Non-Blocking) Sürme:** `HAL_Delay()` yerine `HAL_GetTick()` tabanlı zamanlama kullanılarak motor dönerken gelen yeni komutların ve butonların anında algılanması.
* **Tam Adım ve Yarım Adım Desteği:** 4 fazlı çift bobinli tam adım (yüksek tork) ve 8 fazlı yarım adım (daha yüksek çözünürlük / yumuşak dönüş) tabloları arasında çalışma anında geçiş.
* **Bobin Enerjisi Kesme:** Durdurma komutunda (`'2'`) tüm sürücü pinleri (`PD12`–`PD15`) sıfırlanarak gereksiz akım çekimi ve motor ısınması önlenir.
* **Karma HAL / LL Mimarisi:** Saat (`RCC`), `FLASH`, `PWR` ve `GPIO` işlemleri hızlı **Low-Layer (LL)** sürücüleriyle; sistem zaman tabanı (**TIM6**) ve `USB_DEVICE` middleware katmanı **HAL** ile yürütülür.

---

## Sistem Mimarisi

```mermaid
flowchart LR
    subgraph PC["Bilgisayar (LabVIEW - OpemLoop.vi)"]
        UI["Front Panel<br/>6 Kontrol Butonu + Stop"] --> VISA["NI-VISA Serial<br/>115200 baud | 50 ms döngü"]
    end

    subgraph MCU["STM32F407G-DISC1 (168 MHz)"]
        USB["USB OTG FS (CN5)<br/>CDC VCP -> usbKomut"]
        CTRL["Ana Kontrol Döngüsü<br/>(HAL_GetTick Zamanlama)"]
        BTN["Fiziksel Butonlar<br/>GPIOC (Pull-Up / Active-Low)"]
        USB --> CTRL
        BTN --> CTRL
    end

    subgraph DRV["Güç & Hareket Katı"]
        ULN["ULN2003A<br/>Sürücü Kartı"] --> MOT["28BYJ-48<br/>5V Step Motor"]
    end

    VISA -->|"ASCII '1'..'6'"| USB
    CTRL -->|"PD12–PD15 (LL GPIO)"| ULN
```

---

## Donanım ve Pin Bağlantıları

### Motor Sürücü ve Haberleşme

| Bileşen / Sinyal | STM32 Pini / Portu | Mod / Yapılandırma | Açıklama |
| :--- | :---: | :--- | :--- |
| **ULN2003A IN1** | `PD12` | Output (Push-Pull, No-Pull) | Step motor faz 1 *(kart üzeri yeşil LED ile ortak)* |
| **ULN2003A IN2** | `PD13` | Output (Push-Pull, No-Pull) | Step motor faz 2 *(kart üzeri turuncu LED ile ortak)* |
| **ULN2003A IN3** | `PD14` | Output (Push-Pull, No-Pull) | Step motor faz 3 *(kart üzeri kırmızı LED ile ortak)* |
| **ULN2003A IN4** | `PD15` | Output (Push-Pull, No-Pull) | Step motor faz 4 *(kart üzeri mavi LED ile ortak)* |
| **USB VCP (Veri)** | `CN5` (Micro-USB) | USB_OTG_FS (Device / CDC) | LabVIEW seri haberleşme bağlantısı |
| **ST-LINK (Programlama)** | `CN1` (Mini-USB) | SWD | Kodu yükleme ve hata ayıklama |
| **Sürücü Beslemesi** | `5V` / `GND` | Güç | ULN2003A beslemesi ve ortak toprak |

### Fiziksel Butonlar (`GPIOC` — Active-Low)

Tüm fiziksel buton pinleri dahili **Pull-Up** direnci ile giriş olarak tanımlanmıştır; basıldığında `0` okunur *(pin numaraları `main.h` içinde tanımlıdır)*:

* `baslat_Pin` → Motoru başlatır
* `durdur_Pin` → Motoru durdurur ve bobinleri kapatır
* `ileri_Pin` → Yönü ileri (saat yönü) yapar
* `geri_Pin` → Yönü geri (ters yön) yapar
* `tamAdim_Pin` → Tam adım moduna geçer
* `yarimAdim_Pin` → Yarım adım moduna geçer

---

## Haberleşme Protokolü

LabVIEW arayüzü, basılan butona karşılık gelen tek karakterlik ASCII komutunu USB Virtual COM Port üzerinden gönderir. Gelen veri `usbd_cdc_if.c` içindeki kesme tarafından `volatile uint8_t usbKomut` değişkenine yazılır ve `main()` içinde işlenir.

| ASCII Komutu | LabVIEW Butonu | Fiziksel Buton Makrosu | İşlev / Durum Değişikliği |
| :---: | :--- | :--- | :--- |
| `'1'` | `start` | `baslat_Pin` | Motoru başlatır (`calisiyor = 1`) |
| `'2'` | `durdur` | `durdur_Pin` | Motoru durdurur (`calisiyor = 0`), `PD12–PD15 = 0` |
| `'3'` | `saat_donus` | `ileri_Pin` | İleri yön (`yon = 1`) |
| `'4'` | `ters_donus` | `geri_Pin` | Geri yön (`yon = 0`) |
| `'5'` | `tam_adim` | `tamAdim_Pin` | Tam adım modu (`mod = 0`, `adimIndeks %= 4`) |
| `'6'` | `yarim_adim` | `yarimAdim_Pin` | Yarım adım modu (`mod = 1`) |

---

## STM32 Yazılım Akışı ve Saat Yapılandırması

### Sistem Saat Ağacı

| Saat / Birim | Değer / Ayar | Açıklama |
| :--- | :---: | :--- |
| **HSE** | `8 MHz` | Harici kristal osilatör |
| **PLL Çarpan / Bölücüler** | `M = /8`, `N = 336`, `P = /2`, `Q = /7` | VCO çıkışı `336 MHz` |
| **SYSCLK / HCLK (AHB)** | `168 MHz` | Flash gecikmesi: `5 WS`, PWR: `Scale 1` |
| **APB1 / APB2** | `42 MHz` / `84 MHz` | Sırasıyla `/4` ve `/2` bölücü |
| **USB 48 MHz Hattı** | `48 MHz` | `PLLQ = /7` |
| **HAL Zaman Tabanı** | `TIM6` | `HAL_TIM_PeriodElapsedCallback` ile `HAL_IncTick()` |

### Ana Döngü Akış Şeması (`main.c`)

```mermaid
flowchart TD
    A["Başlat<br/>HAL_Init, Clock, GPIO, USB_DEVICE"] --> B["Başlangıç Durumu<br/>calisiyor=0, yon=1, mod=0, adimGecikmesi=10 ms"]
    B --> C{"usbKomut != 0?"}
    C -->|"Evet"| D["Komutu Oku & Sıfırla<br/>'1'–'6' switch-case ile durumu güncelle"]
    C -->|"Hayır"| E["Fiziksel GPIOC Butonlarını Oku<br/>(Active-Low)"]
    D --> E
    E --> F{"calisiyor == 1 VE<br/>HAL_GetTick() - sonAdimZamani >= 10 ms?"}
    F -->|"Hayır"| C
    F -->|"Evet"| G["sonAdimZamani = HAL_GetTick()"]
    G --> H{"mod == 0?"}
    H -->|"Tam Adım"| I["tamAdimTablo[adimIndeks] -> PD12..PD15<br/>İndeks: (+1 veya +3) mod 4"]
    H -->|"Yarım Adım"| J["yarimAdimTablo[adimIndeks] -> PD12..PD15<br/>İndeks: (+1 veya +7) mod 8"]
    I --> C
    J --> C
```

### Adım Sürme Tabloları (`IN1..IN4` → `PD12..PD15`)

#### Tam Adım (4 Faz — Çift Bobin)

| İndeks | `PD12` (IN1) | `PD13` (IN2) | `PD14` (IN3) | `PD15` (IN4) |
| :---: | :---: | :---: | :---: | :---: |
| `0` | 1 | 1 | 0 | 0 |
| `1` | 0 | 1 | 1 | 0 |
| `2` | 0 | 0 | 1 | 1 |
| `3` | 1 | 0 | 0 | 1 |

#### Yarım Adım (8 Faz)

| İndeks | `PD12` (IN1) | `PD13` (IN2) | `PD14` (IN3) | `PD15` (IN4) |
| :---: | :---: | :---: | :---: | :---: |
| `0` | 1 | 0 | 0 | 0 |
| `1` | 1 | 1 | 0 | 0 |
| `2` | 0 | 1 | 0 | 0 |
| `3` | 0 | 1 | 1 | 0 |
| `4` | 0 | 0 | 1 | 0 |
| `5` | 0 | 0 | 1 | 1 |
| `6` | 0 | 0 | 0 | 1 |
| `7` | 1 | 0 | 0 | 1 |

* **Motor Hızı:** Varsayılan `adimGecikmesi = 10 ms` (**100 adım/sn**). `main.c` içinden `5–15 ms` aralığında değiştirilerek hız ayarlanabilir.

---

## LabVIEW Arayüzü (`OpemLoop.vi`)

* **Front Panel:** COM port seçimi için `VISA resource name`, 6 adet kontrol butonu (`start`, `durdur`, `saat_donus`, `ters_donus`, `tam_adim`, `yarim_adim`) ve döngüyü sonlandırmak için `stop` butonu bulunur.
* **Block Diagram:** `VISA Configure Serial Port` ile seri port `115200` baud hızında açılır. `50 ms` periyotlu bir `While Loop` içinde 6 buton diziye dönüştürülüp (`Build Array`) ilk `True` olan eleman aranır (`Search 1D Array`).

```mermaid
flowchart LR
    V1["VISA Configure Serial Port<br/>(115200 baud)"] --> ARR["Build Array<br/>(6 Boolean Buton)"]
    ARR --> SRC["Search 1D Array<br/>('True' ara -> indeks 0..5 veya -1)"]
    SRC --> CMP{"indeks >= 0?"}
    CMP -->|"True"| INC["+1 (1..6) -> Decimal String<br/>('1'..'6')"]
    INC --> WR["VISA Write"]
    CMP -->|"False"| WAIT["Wait (50 ms)"]
    WR --> WAIT
    WAIT -->|"stop == False"| ARR
    WAIT -->|"stop == True"| V2["VISA Close"]
```

*(İsteğe bağlı: Repoya `docs/` klasörü açıp ekran görüntülerini ekleyerek aşağıdaki satırların başındaki/sonundaki yorum işaretlerini kaldırabilirsin.)*

<!--
### Arayüz Ekran Görüntüleri
![LabVIEW Front Panel](docs/front_panel.png)
![LabVIEW Block Diagram](docs/block_diagram.png)
-->

---

## Kurulum ve Çalıştırma

### Gereksinimler

* **STM32CubeIDE**
* **LabVIEW** ve **NI-VISA** sürücüsü
* İki adet USB kablosu: `CN1` (Mini-USB, programlama) ve `CN5` (Micro-USB, USB VCP)

### Adımlar

1. **STM32 Yazılımını Yükle:** Projeyi STM32CubeIDE ile içe aktar (**File → Import → Existing Projects into Workspace**), `CN1` üzerinden kartı bağlayıp derle ve karta yükle (**Build & Run**).
2. **USB VCP Bağlantısını Yap:** `CN5` Micro-USB portunu bilgisayara bağla ve Aygıt Yöneticisi'nden atanan **COM** port numarasını kontrol et.
3. **LabVIEW Arayüzünü Çalıştır:** `OpemLoop.vi` dosyasını LabVIEW'de aç, `VISA resource name` kutusundan ilgili COM portunu seç ve **Run** butonuna bas.
4. **Motoru Kontrol Et:** Ekrandaki butonlarla başlatma, durdurma, yön ve adım modu geçişlerini yap; çıkmak için `STOP` butonuna basarak VISA portunun düzgün kapanmasını sağla.

---

## Notlar ve Geliştirme Önerileri

* **LabVIEW Buton Önceliği:** Blok diyagramında `Search 1D Array` kullanıldığı için aynı anda birden fazla buton aktif kalırsa dizide en üstteki buton (`start` → `yarim_adim` sırasıyla) öncelik alır ve her 50 ms'de bir kendi komutunu gönderir. Tek seferlik komut iletimi için butonların mekanik aksiyonunu **Latch When Released** olarak ayarlamak önerilir.
* **Fiziksel Buton Sıçraması (Debounce):** Fiziksel `GPIOC` butonları kullanıldığında, durdurma veya mod değiştirme sırasında sıçrama yaşanmaması için kısa bir yazılımsal debounce eklenebilir.
* **Kapalı Çevrim Geliştirme:** İlerleyen aşamalarda manyetik enkoder (ör. `AS5600`) eklenerek konum/hız geri beslemeli PID kontrol yapısına geçilebilir.
