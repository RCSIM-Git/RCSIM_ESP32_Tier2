# ESP32 Tier 2 – firmware i plan migracji

> Język: **Polski** | [English](README.md)

**Bezpośrednie Wi-Fi z MCS Lite lub GCS** — wybierz tryb Backpack Wi-Fi i wgraj wariant CRWF na ESP32-S3. [Instrukcja AP i STA](CRSF\ESP32V4_CRSF_MultiLink/README_PL.md#crwf). Poniższe porty 12345/12347 dotyczą starszego transportu UDP.

| Katalog | Zawartość | Komunikacja z GCS |
| --- | --- | --- |
| [Legacy](Legacy/) | Szkice `ESP32`, `ESP32V2`, `ESP32V3+GPS+FPV` i ich dokumentacja połączeń | Profil **ESP32 (WiFi Lite Mode)**. Kanały jako tekst CSV przez UDP do ESP32 na 12345, telemetria JSON do PC na 12347. Zachować jako ścieżkę powrotu dla starszych instalacji. |
| [CRSF](CRSF/) | [V2 CRSF z autokalibracją](CRSF/ESP32V2_CRSF/), [V4 MultiLink](CRSF/ESP32V4_CRSF_MultiLink/) i [dongle USB → ESP-NOW](CRSF/ESP32_CRSF_Dongle_Transmitter/) | **ESP32 Tier 2 CRSF (UDP)** dla V2 i domyślnego V4. V4 łączy CRSF po UDP z lokalnym odbiornikiem ELRS po UART2. Dla dongla użyj **CRSF Direct** po USB/COM. |
| [MAVLink](MAVLink/) | Plan i status przyszłego firmware | GCS ma strategię MAVLink z transportem UDP i szeregowym. Do współpracy z ESP32 potrzeba mostka do autopilota albo implementacji protokołu po stronie pojazdu. |

W GCS wybierz **ESP32 Tier 2 CRSF (UDP)** (`ESP32_CRSF`) i ustaw adres ESP32 oraz port docelowy UDP, domyślnie `12345`. Dedykowany profil CRSF nasłuchuje zwrotu telemetrii na lokalnym porcie `12347`, zgodnie z V2 i V4. Dotychczasowy profil **ESP32 (WiFi Lite Mode)** (`ESP32`) nadal uruchamia strategię CSV/JSON, więc zmiana firmware wymaga jawnego wyboru nowego trybu GCS.

Przed wgraniem szkicu Wi-Fi ustaw `RCSIM_WIFI_SSID` i `RCSIM_WIFI_PASSWORD` w lokalnej kopii szkicu poza repozytorium lub przekaż je jako definicje kompilatora w lokalnej konfiguracji. Wbudowany klient MicroLink w V4 korzysta dodatkowo z `RCSIM_TAILSCALE_AUTH_KEY`. Przechowuj własne wartości i gotowe wsady zawierające te dane poza repozytorium.

Szkice Legacy `ESP32` i `ESP32V2` skompilowały się na Arduino-ESP32 3.3.12 dla WROVER. Archiwalny `ESP32V3+GPS+FPV` wymaga doboru starszego środowiska albo osobnego portu. Próba na 3.3.12 wykazała niezgodność wywołań `Wire.getError()` i `esp_task_wdt_init()`.

## Etap 1. CRSF na ESP32-S3

1. Uruchomić V4 jako referencyjny wsad do ręcznej jazdy. Tryb hybrydowy kompiluje się dla ESP32-S3 z TinyGPSPlus 1.0.3. Zbudować osobno warianty ESP-NOW i Serial. Zdefiniować na stałe identyfikatory trybów i wybierać je jednym ustawieniem z błędem kompilacji dla nieobsługiwanej wartości. Obecnie definicje trybów pojedynczych są zakomentowane. Dla bezpośredniego USB potwierdzić zgodność obiektu `Serial` z USB CDC w wybranej konfiguracji płytki oraz rozdzielić logi i binarny CRSF.
2. Potwierdzić dwukierunkowe UDP w dedykowanym trybie **ESP32 Tier 2 CRSF (UDP)**, z portem docelowym `12345` i zwrotnym `12347`. W V4 ograniczyć aktualizację adresu zwrotnego do poprawnych ramek sterowania z dopuszczonego źródła. Skonfigurować routowanie VPN osobno, jeśli pojazd jest za hotspotem.
3. Przed próbą z napędem sprawdzić długość danych ramki `0x16` (22 bajty) przed dekodowaniem, a także CRC, kierunek skrętu, neutralny gaz, mapowanie CH5/ARM i CH6/wybór źródła. Obecny próg ARM interpretuje środkową wartość CH5 jako uzbrojenie, a GCS wysyła wartości środkowe podczas wstrzymania kanałów w oknie konfiguracji ELRS. Ustalić jawne zakresy DISARM i ARM oraz bezpieczny stan przy neutralnych kanałach, po uruchomieniu i po utracie łącza. Punktem odniesienia dla ramek jest [specyfikacja CRSF TBS](https://github.com/tbs-fpv/tbs-crsf-spec/blob/main/crsf.md).
4. Na stanowisku z odłączonym napędem potwierdzić sterowanie i zwrot GPS, baterii, orientacji i statystyk łącza. Skalibrować pomiar napięcia dla używanego pakietu. V4 oblicza procent dla 4S i wstawia zera w pola prądu oraz zużytej pojemności. Sprawdzić kolejno UDP, USB/COM oraz COM 115200 przez dongle i ESP-NOW. W ostatniej ścieżce pojazd wymaga trybu ESP-NOW, zgodnego kanału Wi-Fi i właściwych peerów. W trybie hybrydowym osobno sprawdzić UART2 do odbiornika ELRS (420000, 8N1 w V4), utratę każdego łącza, przejęcie sterowania i powrót do neutralnego wyjścia po utracie obu. Zmierzyć czas reakcji i zweryfikować zachowanie po ponownym połączeniu.

### Port ESP32V2 z autokalibracją PCA9685

- Osobny szkic [ESP32V2_CRSF](CRSF/ESP32V2_CRSF/) bazuje na [V2 Legacy](Legacy/ESP32V2/ESP32V2autocalibPCA/) i zachowuje aktualny profil WROVER, pinout, autokalibrację PCA9685 oraz MJPEG przez HTTP na porcie 81.
- Szkic przyjmuje ramkę kanałów CRSF `0x16` po UDP na `12345` i odsyła próbki MPU6050 jako `0x86` na `12347`. AUX1 (CH5) musi mieć wartość odpowiadającą co najmniej około 1700 µs, aby włączyć sterowanie. Próbki `0x86` mają sześć mierzonych osi. Sprawdzić identyfikację i kalibrację IMU w GCS, ponieważ JSON V2 przenosi także metadane pomiaru.
- Na stanowisku z profilem **ESP32 Tier 2 CRSF (UDP)** sprawdzić skręt, gaz, rozbrojenie, stan po utracie łącza, odczyt sześciu osi i MJPEG przy równoczesnym sterowaniu. Na tej samej płytce porównać z Legacy wynik autokalibracji PCA9685 i szerokości impulsów.

## Etap 2. MAVLink 2 dla telemetrii i autopilota

1. Zacząć od układu **GCS → UDP → ESP32 jako mostek → UART → ArduPilot Rover**. ArduPilot odpowiada za heartbeat, stan uzbrojenia, sterowanie i failsafe, a mostek przesyła MAVLink w obie strony. Jeśli pojazd ma działać samodzielnie na ESP32, zaprojektować jawny profil pojazdu w GCS i rzeczywisty endpoint w firmware. Obecny GCS wymaga aktualnego heartbeatu rozpoznanego pojazdu przed wysyłaniem sterowania. Heartbeat samego urządzenia towarzyszącego tego warunku nie spełnia. [MAVLink Heartbeat](https://mavlink.io/en/services/heartbeat.html).
2. Wystartować od profilu GCS **MAVLink RF (Nomad / XR4)** z transportem **UDP** i jawnie ustalonymi adresami oraz portami w obie strony. Potwierdzić identyfikatory pojazdu i komponentu, odbiór `HEARTBEAT`, `ATTITUDE`, `GPS_RAW_INT` i `SYS_STATUS` lub `BATTERY_STATUS`. Okno telemetrii MAVLink UDP do aplikacji zewnętrznej w GCS pełni odrębną funkcję.
3. Użyć `RC_CHANNELS_OVERRIDE` (tego używa obecnie GCS) i sprawdzić mapowanie skrętu, gazu oraz AUX. Zweryfikować uprawnienia GCS w konfiguracji Rovera, reakcję na ustanie ramek sterowania nawet przy obecnym heartbeacie, komendy ARM/DISARM z `COMMAND_ACK` i priorytet fizycznej aparatury. Najpierw potwierdzić to w Rover SITL i bez napędu. `MANUAL_CONTROL` można rozważyć jako drugi etap, po dodaniu obsługi w ścieżce TX GCS i sprawdzeniu mapowania osi w Roverze. [Sterowanie ręczne](https://mavlink.io/en/services/manual_control.html) · [Komendy i potwierdzenia](https://mavlink.io/en/services/command.html).

## Przejście i odbiór

- Jako pierwszy wdrożyć CRSF dla ręcznej jazdy. Wideo, OSD i odczyt czujników pozostają osobnymi funkcjami. Przed zastąpieniem starszego wsadu sprawdzić, czy jego MJPEG i Walksnail MSP nadal są potrzebne na danym pojeździe.
- Przy uruchamianiu MAVLink pozostawić CRSF na fizycznym radiu tam, gdzie pojazd ma je jako ręczne przejęcie. Wybrać jedno miejsce rozstrzygania, które źródło steruje wyjściami, i sprawdzić utratę kolejno każdego łącza. Kryterium akceptacji to poprawne sterowanie i telemetria wraz z przewidywalnym rozbrojeniem oraz przejęciem.
- Zachować kopię konfiguracji GCS i działający wsad Legacy dla każdej migrowanej płytki. Przy zmianach w GCS użyć jawnego wyboru protokołu i transportu, zachować istniejące profile i uzupełnić etykiety GUI we wszystkich ośmiu językach.

Odczyt kodu i 51 istniejących testów GCS potwierdziły działanie ścieżek programowych objętych testami (`test_crsf_transports.py`, `test_mavlink_udp_ports.py`, `test_mavlink_strategy.py`). W Arduino-ESP32 3.3.12 skompilowały się V2 CRSF dla `esp32:esp32:esp32wrover`, V4 w domyślnym trybie hybrydowym dla `esp32:esp32:esp32s3` oraz dongle dla `esp32:esp32:esp32`. Połączenie GCS z płytką i zachowanie wyjść PWM wymagają prób stanowiskowych.

## Licencja

Kod RCSIM jest objęty licencją GPL-3.0-only; pełny tekst znajduje się w [LICENSE](LICENSE). Arduino-ESP32 ma licencję LGPL-2.1. Zależnie od szkicu wymagane są zewnętrzne biblioteki: PPMEncoder (MIT), Bolderflight SBUS (MIT), MPU6050_light (MIT), TinyGPSPlus (LGPL-2.1), Adafruit PWM Servo Driver (BSD-3-Clause), Adafruit BusIO (MIT) oraz Adafruit BNO08x (MIT). Nie są dołączone. Nie publikuj własnych haseł Wi-Fi ani klucza Tailscale w repozytorium.
