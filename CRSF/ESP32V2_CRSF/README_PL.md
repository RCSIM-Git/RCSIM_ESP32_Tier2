# RCSIM - ESP32V2 CRSF z Autokalibracją PCA9685

Projekt ten stanowi bezprzewodowy koncentrator sterowania i telemetrii (Hub), który łączy w sobie obsługę strumieniowania wideo (MJPEG), telemetrię z czujnika IMU (MPU6050) oraz sterowanie serwami przez sieć za pomocą sterownika PCA9685 z  funkcją automatycznej kalibracji sprzętowej.

## Funkcje Kluczowe

1. **Autokalibracja Sprzętowa PCA9685 (`calibratePCA9685`):**
   * Układy PCA9685 posiadają wewnętrzne oscylatory o częstotliwości nominalnej 25 MHz, jednak wykazują one spory rozrzut produkcyjny i dryft termiczny. Powoduje to, że rzeczywisty czas trwania impulsu PWM różni się od zadeklowanego.
   * Hub wykorzystuje pętlę sprzężenia zwrotnego: kanał 15 (`CALIBRATION_CH`) z PCA9685 wysyła testowy sygnał 1500 us bezpośrednio do pinu GPIO 12 (`CALIBRATION_PIN`) mikrokontrolera ESP32.
   * ESP32 mierzy czas trwania impulsu wysokiego za pomocą `pulseIn()` i koryguje częstotliwość wewnętrznego oscylatora układu PCA9685 w pętli (do 15 prób), dopóki błąd nie spadnie poniżej 3 mikrosekund.
   * Wynikowa, skalibrowana częstotliwość jest zapisywana za pomocą `pca.setOscillatorFrequency(currentFreq)`.

2. **Sterowanie CRSF przez UDP:**
   * Odbiór ramki CRSF `RC_CHANNELS_PACKED (0x16)` z 16 kanałami 11-bitowymi na porcie `12345`.
   * Odrzucanie ramek ze złą długością lub CRC8 DVB-S2.
   * Przeliczanie mikrosekund (1000-2000 us) na wartości rejestrów PCA9685 bez spowalniających operacji zmiennoprzecinkowych.
   * Odrzucenie całego pakietu, jeśli dowolny kanał wykracza poza zakres GCS 172–1811 jednostek CRSF. Aby uzbroić sterowanie, AUX1 (CH5) musi osiągnąć wartość odpowiadającą około 1700 µs. Powiązane wyjście PWM pozostaje w pozycji neutralnej.

3. **Strumień Wideo (ESP32-CAM):**
   * Strumieniowanie obrazu w standardzie MJPEG przez HTTP na porcie `81`.
   * Obsługa profili płytek: AI Thinker, ESP32-Wrover-Dev oraz LilyGo T-SimCam S3.
   * Obsługa wątkowości w systemie FreeRTOS (strumień wideo działa w osobnym asynchronicznym wątku przypiętym do rdzenia 0).

4. **Telemetria IMU:**
   * Odczyt danych z czujnika MPU6050 (akcelerometr + żyroskop) po szynie I2C.
   * Wysyłanie ramki IMU CRSF `0x86` do GCS przez UDP na port `12347`.

5. **Zabezpieczenie Failsafe:**
   * Watchdog sieciowy: utrata Wi-Fi ustawia wyjścia w pozycji neutralnej. Hub ponawia próbę połączenia co pięć sekund.
   * Watchdog sterowania: brak poprawnej ramki CRSF przez ponad `500 ms` aktywuje `triggerFailsafe()` i ustawia wyjścia w pozycji neutralnej (1500 us).

W GCS wybierz **ESP32 Tier 2 CRSF (UDP)** i ustaw adres ESP32 oraz port docelowy `12345`. GCS nasłuchuje telemetrii na porcie `12347`. W Arduino IDE otwórz `ESP32V2_CRSF.ino`.

## Schemat Połączeń (Wymagany do Autokalibracji)

Aby funkcja autokalibracji działała poprawnie, należy fizycznie połączyć:
* **PCA9685 Kanał 15 (Sygnał PWM - żółty/biały przewód)** -> **ESP32 GPIO 12**
* Wspólna masa (GND) musi być podłączona pomiędzy ESP32, PCA9685 oraz zasilaniem serw.

## Konfiguracja I2C

Urządzenia peryferyjne podłączone są do dedykowanych pinów I2C zależnie od profilu płytki:
* Np. dla profilu WROVER: `SDA = 13`, `SCL = 14`.
* Hub posiada wbudowany skaner szyny I2C (`i2c_scan()`), który na starcie systemu wypisuje w terminalu szeregowym (115200 bps) wszystkie wykryte urządzenia (szczególnie poszukując adresów `0x40` dla PCA9685 oraz `0x68` dla IMU).

---

## 🛠️ Instalacja i Konfiguracja Środowiska (Arduino IDE)

### 1. Dodanie obsługi płytek ESP32
1. W Arduino IDE wejdź w **Plik** -> **Preferencje** (`Ctrl + ,`).
2. W polu **Dodatkowe adresy URL do menedżera płytek** (Additional Boards Manager URLs) wklej oficjalny adres:
   ```text
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Otwórz **Menedżer Płytek** (**Narzędzia** -> **Płytka** -> **Menedżer płytek...**).
4. Wyszukaj frazę `esp32` (autor: *Espressif Systems*) i kliknij **Zainstaluj** (wersja 2.0.x / 3.x).

---

### 2. Wymagane Biblioteki (Menedżer Bibliotek)
W **Menedżerze Bibliotek** (**Narzędzia** -> **Zarządzaj bibliotekami...** / `Ctrl + Shift + I`) zainstaluj:

- **Adafruit PWM Servo Driver Library** (autor: *Adafruit*) — do sterowania PCA9685.
- **Adafruit BusIO** (autor: *Adafruit*) — biblioteka pomocnicza dla magistrali I2C/SPI Adafruit.
- **MPU6050_light** (autor: *rfetick*) — szybki odczyt telemetrii IMU.
- *Uwaga:* `esp_camera`, `WiFi`, `WiFiUdp`, `Wire` są wbudowane w rdzeń ESP32 i nie wymagają instalacji.

---

### 3. Ustawienia Kompilatora i Wgrywania (Menu Narzędzia / Tools)

| Parametr w menu Narzędzia | Wartość | Opis |
|---|---|---|
| **Board (Płytka)** | `"ESP32 Wrover Module"` lub `"AI Thinker ESP32-CAM"` | Zależnie od modelu płytki |
| **Partition Scheme** | **`"Huge APP (3MB No OTA/1MB SPIFFS)"`** | **KRYTYCZNE!** Wymagane, by pomieścić stos wideo MJPEG i Wi-Fi |
| **Flash Frequency** | `40MHz` | Stabilna częstotliwość pamięci Flash |
| **Flash Mode** | `DIO` | Standardowy tryb dostępu do Flash |
| **Core Debug Level** | `None` | Brak zbędnego spamu na porcie UART |
| **Erase All Flash Before Sketch Upload** | `Disabled` | Standardowy tryb |
| **Upload Speed** | `115200` (lub `921600`) | `115200` zapewnia stabilny transfer bez błędów transmisji |
| **Port** | Wybierz odpowiedni port COM (np. `COM10`) | Port szeregowy programatora |

---

### 4. Procedura Wgrywania (ESP32-CAM)
1. **Tryb Bootloadera:** Połącz pin **`GPIO 0` (IO0)** z pinem **`GND`**.
2. Wciśnij przycisk **`RST`** na płytce.
3. W Arduino IDE kliknij **Wgraj** (Upload).
4. Po zakończeniu wgrywania: **odłącz `GPIO 0` od `GND`** i wciśnij **`RST`**, aby uruchomić program.
5. **Zasilanie:** Płytkę należy zasilać ze stabilnego źródła 5V (np. zewnętrzny BEC 5V/2A), unikając zasilania kamery z cienkich linii 3.3V programatorów USB.
