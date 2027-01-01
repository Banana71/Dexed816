# Dexed816

Quellenbasis und Dokumentation für **Dexed816** – eine 6-OP-FM-Synth-Anwendung
(Raspberry Pi, bare metal) auf Basis der beiden Open-Source-Projekte
[Circle](https://github.com/rsta2/circle) und
[Synth_Dexed](https://codeberg.org/dcoredump/Synth_Dexed).

Stand: **2027-01-01** – v0.4.4: Circle-Bare-Metal-Start, SSD1306-Statusanzeige über
I²C, 440-Hz-Testton über I²S/PCM5102 sowie WLAN, FatFs-SD-Karte und FTP-Server
(ab v0.4.4 mit optionalem, geschütztem `dexed816.ini` für die FTP-Zugangsdaten, damit
`minidexed.ini` per FTP kopiert werden kann).
Synth_Dexed ist eingebunden, wird aber noch nicht initialisiert.

## Feste externe Stände

| Bibliothek | Original | Eigener GitHub-Mirror | Fester Stand | Lizenz |
|---|---|---|---|---|
| Circle | https://github.com/rsta2/circle | https://github.com/Banana71/Circle | `master` = `20bc3101116de089a9a6deb6d5d909725cbf26be` | GPL-3.0 |
| hostap (Circle-Untermodul) | https://github.com/rsta2/hostap | https://github.com/Banana71/hostap | Gitlink in Circle = `966cab4a3bc958e7ff304a46d91a6172a1bfecaf` | GPL-2.0 |
| Synth_Dexed | https://codeberg.org/dcoredump/Synth_Dexed | https://github.com/Banana71/Synth_Dexed | Tag `2.0` = `0dfa716f14924c72357cd858bb33972f742bc827` | GPL-3.0 + Apache-2.0 (msfa) |

Beide Mirrors sind **festgeschriebene Schnappschüsse** (Spiegelung vom 2027-01-01)
und werden **nicht automatisch aktualisiert**. Updates erfolgen ausschließlich nach
ausdrücklicher Entscheidung und erfolgreichem Funktionstest.

## Dokumentation

- [docs/THIRD_PARTY_MIRRORS.md](docs/THIRD_PARTY_MIRRORS.md) – Original-Repositories, Mirrors,
  Commits, Tags, Lizenzen, Submodul-Einbindung, Update-Regeln
- [docs/VERIFICATION_2027-01-01.md](docs/VERIFICATION_2027-01-01.md) – Verifikationsprotokoll der Spiegelung
- [tools/verify-mirrors.ps1](tools/verify-mirrors.ps1) – Prüfskript (nur lesend) gegen die
  Snapshots in `tools/mirror-snapshot-Circle.txt` und `tools/mirror-snapshot-Synth_Dexed.txt`

## Verzeichnisstruktur

```
src/                 Circle-Anwendung (main.cpp, kernel.cpp/h, version.h, config.h, Makefile)
src/statusdisplay.*  Statusanzeige (2 Zeilen, Mutex-geschützt für Task-Zugriff)
src/oscillator.*     Sinus-Oszillator, unverändert aus Circle sample/34-sounddevices
src/synthmodule.h    Basisklasse des Oszillators, unverändert aus Circle sample/34-sounddevices
src/net/dexnetconfig.*  minidexed.ini lesen (nur lesen, nie schreiben)
src/net/netmanager.*    WLAN-Gerät + CNetSubSystem + WPA-Supplicant
src/net/nettask.*       Netzwerk-Task (Status, DHCP, FTP-Start)
src/net/ftpserver.*     FTP-Listener (Port 21, max. 1 Client)   [Basis: mt32-pi]
src/net/ftpworker.*     FTP-Session und Dateioperationen        [Basis: mt32-pi]
src/net/ftppath.*       Pfadnormalisierung/-validierung, Denylist
config/              circle-config.mk, minidexed.ini.sample, wpa_supplicant.conf.sample,
                     dexed816.ini.sample (FTP-Zugangsdaten, geschützt)
third_party/Circle/      Submodul, Pin 20bc3101… (Circle 51.1.1)
third_party/Synth_Dexed/ Submodul, Pin 0dfa716f… (Release 2.0), noch nicht eingebunden
.github/workflows/build-pi3.yml   CI-Build (AArch64, Raspberry Pi 3)
tools/, docs/        Mirror-Werkzeuge und Dokumentation (unverändert)
```

## Build (Boot-Test, Raspberry Pi 3 Model A+, AArch64)

Ziel: `kernel8.img` (`AARCH = 64`, `RASPPI = 3`, `PREFIX64 = aarch64-none-elf-`).
Empfohlene Toolchain: **Arm GNU Toolchain 15.2.Rel1** (`aarch64-none-elf`),
SHA256 `66f7ce7c1bf662f589a4caf440812375f3cd8000a033ccf0971127a0726d6921`.

```bash
# 1) Submodule holen (addon/lvgl/lvgl wird NICHT gebraucht)
git submodule update --init third_party/Circle third_party/Synth_Dexed

# 1b) hostap (Circle-Untermodul addon/wlan/hostap) über den eigenen Mirror holen –
#     der Gitlink-Commit 966cab4a… in Circle bleibt unverändert
git -C third_party/Circle \
    -c submodule."addon/wlan/hostap".url=https://github.com/Banana71/hostap.git \
    submodule update --init addon/wlan/hostap

# 2) Circle konfigurieren und bauen
cp config/circle-config.mk third_party/Circle/Config.mk
(cd third_party/Circle && ./makeall -j"$(nproc)")

# 3) Addons bauen (nicht Teil von makeall)
make -C third_party/Circle/addon/display    -j"$(nproc)"
make -C third_party/Circle/addon/fatfs      -j"$(nproc)"
make -C third_party/Circle/addon/SDCard     -j"$(nproc)"
make -C third_party/Circle/addon/Properties -j"$(nproc)"
(cd third_party/Circle/addon/wlan && ./makeall --nosample -j"$(nproc)")

# 4) Dexed816-Kernel bauen  ->  src/kernel8.img
make -C src

# 5) Raspberry-Pi-Firmware holen (Revision ist in third_party/Circle/boot/Makefile gepinnt)
make -C third_party/Circle/boot firmware
```

Die WLAN-Firmware wird im CI aus `RPi-Distro/firmware-nonfree` (Commit `c9d3ae65…`)
geladen und per SHA256 geprüft (siehe Workflow); für einen lokalen Build kopiert man
die Dateien nach `firmware/` auf die SD-Karte (siehe SD-Kartentabelle).

Referenz-Build ist der GitHub-Actions-Workflow `.github/workflows/build-pi3.yml`
(er prüft zusätzlich, dass die Submodul-Pins exakt den dokumentierten Commits entsprechen).

### SD-Karte (FAT32, erste Partition)

| Datei | Herkunft |
|---|---|
| `kernel8.img` | Build (`src/kernel8.img`) |
| `bootcode.bin`, `start.elf`, `fixup.dat` | `third_party/Circle/boot/` (Firmware) |
| `LICENCE.broadcom`, `COPYING.linux` | `third_party/Circle/boot/` (Lizenzen, mitkopieren) |
| `config.txt` | Kopie von `third_party/Circle/boot/config64.txt` (setzt `arm_64bit=1`, `kernel=kernel8.img` für `[pi3]`/`[pi3+]`) |
| `firmware/brcmfmac43455-sdio.bin`, `.txt`, `.clm_blob` | WLAN-Firmware CYW43455 (Pi 3 A+/B+, Pi 4), aus dem CI-Artefakt |
| `firmware/brcmfmac43455-sdio.raspberrypi,5-model-b.*` | WLAN-Firmware Raspberry Pi 5 (gleicher Inhalt) |
| `wpa_supplicant.conf` | **vom Anwender** aus `wpa_supplicant.conf.sample` erstellt (SSID/Passwort) |
| `minidexed.ini` | **vom Anwender** aus `minidexed.ini.sample` erstellt (Netzwerk/FTP) |
| `dexed816.ini` | **optional, empfohlen:** vom Anwender aus `dexed816.ini.sample` erstellt (nur `FTPUsername`/`FTPPassword`) |

Keine weitere Device-Tree-Datei nötig: die gepinnte Firmware enthält für den
Raspberry Pi 3 keine separate `bcm2710-rpi-3-a-plus.dtb`, Circle nutzt die im
`start.elf` eingebaute DTB.

Es wird **keine** `cmdline.txt` ausgeliefert. Die UART (GPIO14/GPIO15) bleibt
unangetastet und ist für die spätere MIDI-Kommunikation reserviert.

### Diagnoseanzeige: SSD1306 über I²C

| Parameter | Wert |
|---|---|
| Controller | SSD1306, 128 × 32 Pixel, I²C-Adresse **0x3C** |
| Verdrahtung | SDA = GPIO2 (Pin 3), SCL = GPIO3 (Pin 5) |
| Circle-Treiber | `CI2CMaster(1, FALSE, 0)` → I²C-Gerät 1, Konfiguration 0 = GPIO2/GPIO3 (Pi 2/3/4), 100 kHz |
| Anzeige | `CSSD1306Display` + `CTerminalDevice` mit **`Font8x12`** (Zeichenzelle 8 × 15 px → 16 Spalten, 2 Zeilen) |

Ablauf der Initialisierung (jede Meldung erscheint erst nach dem erfolgreichen Schritt):

```
DEXED816 BOOT   /  Circle OK        (Circle initialisiert, I²C + Display arbeiten)
DEXED816 BOOT   /  I2C OK
DEXED816 BOOT   /  SSD1306 READY
Dexed816 0.3.0  /  I2S START...
Dexed816 0.3.0  /  I2S ACTIVE
Dexed816 0.3.0  /  440Hz TEST       (Endzustand, danach 1-Hz-Heartbeat der Act-LED)
```

Zum Font: `CTerminalDevice` nutzt standardmäßig `Font8x16` – dessen Zeichenzelle ist
wegen `extra_height = 3` **19 px** hoch, in 32 px Höhe passt also nur **eine** Zeile
(jedes `\n` scrollt die erste Zeile weg). Deshalb ist `Font8x12` (Zelle 8 × 15 px)
fest eingestellt: 2 Zeilen à 15 px, 16 Spalten.

Schlägt ein Schritt fehl, ist noch kein Ausgabemedium verfügbar; der Fehler wird
über die **Act-LED** signalisiert (n Blinks, dann 1,5 s Pause, endlos).
Ab Schritt 5 ist das Display bereits aktiv: dann wird der Fehler zusätzlich in
Zeile 2 angezeigt (`I2S ALLOC FAIL`, `I2S QUEUE FAIL`, `I2S START FAIL`,
`I2S STOPPED`).

| Blinks | Fehlgeschlagener Schritt |
|---|---|
| 1 | `CI2CMaster::Initialize()` (I²C-Controller) |
| 2 | kein ACK auf 0x3C (Display nicht gefunden / Verdrahtung) |
| 3 | `CSSD1306Display::Initialize()` (SSD1306-Kommando abgelehnt) |
| 4 | `CTerminalDevice::Initialize()` (Speicher/Terminal) |
| 5 | `CI2SSoundBaseDevice` nicht anlegbar oder `AllocateQueue()` fehlgeschlagen |
| 6 | `CI2SSoundBaseDevice::Start()` fehlgeschlagen (Clock/DMA) |
| 7 | `IsActive()` im Betrieb unerwartet FALSE (I²S/DMA gestoppt) |

Hinweise:

- Die Zeile „Circle init…" ist nicht darstellbar: vor erfolgreicher I²C- und
  Display-Initialisierung gibt es kein Ausgabemedium (UART für MIDI reserviert,
  HDMI wird nicht verwendet).
- **Kein Framebuffer:** Die App legt keinen `CScreenDevice` an, daher bleibt am
  HDMI-Monitor der Rainbow-Splash der GPU-Firmware stehen – auch bei fehlerfreiem
  Start. Der Rainbow Screen ist **kein** Fehlerindikator.
- Die zuvor genutzte serielle Debugausgabe (`CSerialDevice`, `logdev=ttyS1`) wurde
  entfernt: Sie blockierte bei fehlendem UART-Takt (`enable_uart=1` ist in Circles
  `config64.txt` nicht gesetzt) in `CSerialDevice::Write()` in einer Endlosschleife
  (TXFF-Warteschleife) und ließ die App nach den 5 Start-Blinks hängen.

### Audio: I²S + PCM5102 (ab v0.3.0)

Der Raspberry Pi 3 ist I²S-**Master** und gibt einen 440-Hz-Sinuston aus
(1 s Ton, 1 s Pause, 10 ms Fade ein/aus, ca. 20 % Aussteuerung, beide Kanäle identisch).

| Parameter | Wert |
|---|---|
| Circle-Klasse | `CI2SSoundBaseDevice` (`DeviceModeTXOnly`, Master, `pI2CMaster = 0`) |
| Hardwareformat | `SoundFormatSigned24_32` (24 Bit in 32-Bit-Wörtern, vom Circle-Treiber vorgegeben) |
| Schreibformat | `SoundFormatSigned16`, 2 Kanäle (`SetWriteFormat`) |
| Sample-Rate | 48000 Hz |
| DMA-Chunk | `CHUNK_SIZE` = 3840 Wörter = 1920 Frames = 40 ms |
| Queue | `AllocateQueue(100)` → 100 ms, wird alle 50 ms nachgefüllt |
| Interrupts | `CInterruptSystem::Get()` (von Circles `sysinit()` bereits initialisiert) |
| Timer | `CTimer m_Timer (CInterruptSystem::Get())` + `m_Timer.Initialize()` – **Pflicht**: `CI2SSoundBaseDevice` ruft im Konstruktor `CTimer::Get()->usDelay()` und `CTimer::Get()` hat `assert (s_pThis != 0)` |
| I²C | **nicht** verwendet – kein DAC-Controller, der Bus bleibt beim SSD1306 |

**I²S-GPIO-Belegung** (verifiziert in `lib/sound/i2ssoundbasedevice.cpp`: `nPinBase = 18`, ALT0):

| Signal | GPIO | Physischer Pin |
|---|---:|---:|
| PCM_CLK / BCLK | GPIO18 | 12 |
| PCM_FS / LRCLK | GPIO19 | 35 |
| PCM_DOUT → PCM5102 DIN | GPIO21 | 40 |
| PCM_DIN | GPIO20 | 38 (nicht konfiguriert, nur bei RX/TXRX) |

**PCM5102A-Verdrahtung** (Modul-Beschaltung prüfen):
BCLK ← GPIO18, LRCK ← GPIO19, DIN ← GPIO21, GND ↔ GND, VIN ← 5 V (je Modul auch 3,3 V),
**SCK → GND** (interner PLL aus BCK), **FMT → GND** (I²S-Format), **XSMT → 3V3** (nicht gemutet),
FLT/DEMP → GND. GPIO2/3 (SSD1306) und GPIO14/15 (UART/MIDI) bleiben unberührt.

**Datenfluss:**

```
COscillator (440 Hz Sinus, Phase bleibt über Blockgrenzen erhalten)
  → Hüllkurve (1 s Ton / 1 s Pause, 10 ms Fade)
  → s16-Stereo-Frames (Dual Mono, 20 % Pegel)
  → CSoundBaseDevice::Write()   (16 Bit → 24-in-32-Bit-Wandlung durch Circle)
  → Sound-Queue (100 ms)  →  DMA-Chunk (40 ms)  →  I²S  →  PCM5102
```

**Bekannte Einschränkungen:**

- Kein DAC-Erkennungssignal: `Start() == TRUE` heißt nur, dass Clock und DMA laufen –
  ob der PCM5102 hörbar ausgibt, ist **nur durch Hören** nachweisbar.
- `COscillator` rechnet `SAMPLE_RATE / 440 + 0.5 = 109` Samples pro Periode → tatsächlich
  **440,37 Hz** (+0,08 %, unhörbar).
- Der 50-ms-Takt der Nachfüll-Schleife ist ein Busy-Wait (`CTimer::SimpleMsDelay`);
  ein `CScheduler` (`lib/sched`) wird nicht benötigt und nicht gelinkt.
- Latenz: 2 DMA-Puffer à 40 ms ≈ 80 ms.
- Kein LFO, keine Modulation, keine Klangsteuerung – reiner Testton.
- **Assert-Diagnose:** Ab v0.3.1 schreibt `CLogger` (Level `LogWarning`) auf das
  Display (`SetNewTarget(&m_Terminal)`). Schlägt eine Circle-Assertion fehl, erscheint
  „assertion failed: …" auf dem OLED, statt dass der Start still hängen bleibt
  (genau das war die Ursache in v0.3.0: fehlender `CTimer`).

### Netzwerk: WLAN, SD-Karte und FTP (ab v0.4.0)

Nach dem Audio-Start (440-Hz-Ton läuft weiter) bringt ein eigener Task das Netzwerk hoch:

```
Circle sysinit → I2C/SSD1306 → SD-Karte (SDHOST) + minidexed.ini → I2S/440 Hz starten
              → Net-Task: CBcm4343Device (FW aus SD:/firmware/) → CNetSubSystem (DHCP)
              → CWPASupplicant (SD:/wpa_supplicant.conf) → DHCP-IP → FTP-Server (Port 21)
```

| Komponente | Wert |
|---|---|
| WLAN-Gerät | `CBcm4343Device("SD:/firmware/")`, Firmware CYW43455 (Pi 3 A+/B+, Pi 4) + Pi-5-Variante |
| Netzwerk | `CNetSubSystem(…, NetDeviceTypeWLAN)`, DHCP (oder statisch), Hostname aus INI |
| Authentifizierung | `CWPASupplicant("SD:/wpa_supplicant.conf")` (Circle-Format, Datei vom Anwender) |
| SD-Karte | `CEMMCDevice` (auf Pi 3 standardmäßig **SDHOST**, EMMC bleibt für WLAN-SDIO) + `f_mount("SD:")` + FatFs (`FF_USE_LFN 3`, `FF_FS_REENTRANT 1`) |
| FTP | Port **21**, PASV-Port **9000** (fest), max. **1** Client, Idle-Timeout 60 s; `LIST` im **UNIX-`ls -l`-Format** (passend zu `SYST UNIX Type: L8`, wird von FileZilla und Total Commander erkannt) |
| Audio | Queue **1000 ms** (`AllocateQueue(1000)`), Nachfüllung alle 50 ms per `CScheduler::MsSleep`, `Yield()` in allen Transfer-Schleifen |

**Konfiguration** – `SD:/minidexed.ini` (nur lesen, wird nie von Dexed816 geschrieben;
Beispiel: `config/minidexed.ini.sample`):

| Parameter | Default | Bedeutung |
|---|---|---|
| `NetworkEnabled` | 0 | 1 = WLAN/DHCP/FTP starten |
| `NetworkType` | `wlan` | `wlan` implementiert; `ethernet` vorbereitet, nicht implementiert |
| `NetworkDHCP` | 1 | 1 = DHCP, 0 = statische Adresse |
| `NetworkHostname` | `dexed816` | Hostname für DHCP |
| `NetworkIPAddress` / `NetworkSubnetMask` / `NetworkDefaultGateway` / `NetworkDNSServer` | – | nur bei `NetworkDHCP=0` |
| `NetworkFTPEnabled` | 0 | 1 = FTP-Server starten |
| `FTPUsername` / `FTPPassword` | – | **beide Pflicht**; fehlt eines → kein FTP-Start (`FTP NO CRED`). Empfohlen: in `dexed816.ini` (siehe unten), sonst in `minidexed.ini` |
| `NetworkMDNSEnabled` | 0 | 1 = `_ftp._tcp` per `CmDNSPublisher` ankündigen |

**Sicherheit (wichtig):** FTP überträgt Benutzername, Passwort und Daten **unverschlüsselt**.
Nur für ein vertrauenswürdiges lokales Netz gedacht – **keine Portweiterleitung ins Internet**.
- Kein anonymer Zugang; ohne Benutzer/Passwort startet der Server nicht.
- Wurzelverzeichnis ist ausschließlich `SD:` (keine Volume-Navigation, kein Zugriff auf andere Laufwerke).
- Pfadvalidierung vor jeder Dateioperation: `..` wird aufgelöst und am SD-Root abgeschnitten,
  `:`, `\`, Steuerzeichen und überlange Namen werden abgelehnt → kein Ausbruch aus `SD:`.
- **Geschützte Dateien** (in jedem Verzeichnis, Groß/Kleinschreibung egal): `wpa_supplicant.conf`
  und `dexed816.ini` → **kein Download, kein SIZE, kein Umbenennen, kein Löschen, nicht in LIST/NLST**.
  Upload ist erlaubt (atomar, siehe unten). `minidexed.ini` ist nur dann geschützt, wenn die
  FTP-Zugangsdaten **nicht** in `dexed816.ini` stehen (siehe „minidexed.ini per FTP kopieren“).
- **Atomarer Upload:** Daten gehen in `<ziel>.dxpart`, danach `f_sync`/`f_close`, erst dann wird die
  vorhandene Zieldatei gelöscht und die Temp-Datei umbenannt. Bei Abbruch/Fehler bleibt das Original
  unverändert, die `.dxpart`-Datei wird entfernt und nie in Listings gezeigt.
- Passwörter erscheinen weder auf dem Display noch in Logs.
- **Wichtig für die Puffergrößen (Circle-Eigenheit):** `CSocket::Receive()` wirft den Rest
  eines empfangenen TCP-Segments weg, wenn der übergebene Puffer kleiner als das Segment
  ist (MSS 1460 B). Deshalb sind alle Empfangspuffer des FTP-Servers **2048 Bytes**
  (`m_DataBuffer`, Kommando- und Kontrollpuffer) – mit 512 B wurden vorher ~65 % der
  Upload-Daten verworfen (12,3 MB gesendet → 4,3 MB gespeichert).

**`minidexed.ini` per FTP kopieren (ab v0.4.4):**
1. `dexed816.ini.sample` auf die SD-Karte kopieren, in `dexed816.ini` umbenennen und
   `FTPUsername`/`FTPPassword` eintragen (die gleichen Zugangsdaten wie bisher).
2. `FTPUsername`/`FTPPassword` aus `minidexed.ini` **entfernen** (oder auskommentieren) –
   sonst steht das Passwort weiter in einer dann frei lesbaren Datei.
3. Neu starten. Dexed816 liest die Zugangsdaten jetzt aus `dexed816.ini`; `minidexed.ini`
   ist damit ein normales Konfigurationsfile: **sichtbar in LIST/NLST, Download (RETR),
   SIZE, Umbenennen, Löschen und atomarer Upload** sind erlaubt – also mit Total Commander
   oder FileZilla einfach kopierbar. `dexed816.ini` und `wpa_supplicant.conf` bleiben geschützt.

Hinweis: Die Schutz-Entscheidung fällt **beim Start**. Lädt man `dexed816.ini` erst während
einer FTP-Sitzung hoch, wird `minidexed.ini` erst nach dem nächsten Neustart frei.
Ohne `dexed816.ini` bleibt alles wie bisher (Zugangsdaten aus `minidexed.ini`,
`minidexed.ini` geschützt).

**Warum nicht in `wpa_supplicant.conf`?** Das wurde geprüft und ist **nicht** möglich:
Circle baut wpa_supplicant ohne `WPA_IGNORE_CONFIG_ERRORS` (`wpa_supplicant/Makefile.circle`).
Ein unbekannter globaler Eintrag wie `FTPUsername=admin` erzeugt in
`wpa_config_process_global()` einen Fehler (`unknown global field`), `wpa_config_read()`
zählt ihn auf `errors` und verwirft dann die **komplette** Konfiguration (`config = NULL`) –
das WLAN würde gar nicht mehr starten.

**Anzeige (SSD1306, 16×2):** `DEXED816 / WLAN INIT` → `DEXED816 / WLAN CONNECT` →
`IP 192.168.1.10 / FTP READY`. Weitere Zustände: `FTP OFF`, `FTP NO CRED`, `FTP FAIL`,
`NO WLAN / 440Hz TEST` (Verbindung verloren), `WLAN FAIL`, `WLAN NO IP` (60 s ohne DHCP).
Die IP-Adresse ist die tatsächlich vom DHCP bezogene Adresse; bei Adressen über 13 Zeichen
entfällt das `IP `-Präfix.

**Bekannte Einschränkungen:**
- Nur **WLAN** ist implementiert; Ethernet (Pi 4/5 `CBcm54213Device`, USB-LAN78xx) ist in
  Circle vorhanden, aber hier nicht eingebunden und nicht getestet.
- WLAN-Firmware für CYW43430 (Pi 3B/Zero W) ist **nicht** enthalten (kann analog ergänzt werden).
- Der erste WLAN-Init blockiert kurz (Firmware-Upload über SDIO); die 1000-ms-Audio-Queue
  überbrückt das. Ein einzelner Knackser beim allerersten Boot ist möglich.
- FTP ist unverschlüsselt (siehe oben) und auf einen Client begrenzt.
- mDNS ist optional und standardmäßig aus.

**Diagnose (ab v0.4.1):**
- `SD:/dexed816.log` – wird bei Bedarf geschrieben: Audio-Stall-Ereignisse immer
  (`AUDIO STALL: <n> of 48000 frames in queue`), der komplette FTP-Dialog nur mit
  `NetworkDebug=1` (`<` = Kommando vom Client, `>` = Antwort; `PASS` wird maskiert).
- Ein `AUDIO STALL`-Eintrag bedeutet: die Sound-Queue lief leer (Software-Störung,
  z. B. ein Task hat zu lange blockiert). **Kein** Eintrag trotz Knacksen deutet auf
  Datenkorruption oder ein elektrisches Problem hin (z. B. WLAN-Stromspitzen auf der
  Versorgung des PCM5102).
- Gegenprobe: `NetworkEnabled=0` in `minidexed.ini` und neu starten. Knackst es dann
  nicht mehr, hängt es mit der Netzwerk-Aktivität zusammen.

**Herkunft des FTP-Codes:** `src/net/ftpserver.*` und `src/net/ftpworker.*` sind von
**mt32-pi** (https://github.com/dwhinham/mt32-pi, © 2020-2023 Dale Whinham, GPL-3.0)
abgeleitet; die Copyright- und Lizenzhinweise stehen unverändert in den Dateiköpfen.
Die DreamDexed-Implementierung (`Banana71/DreamDexed`, Branch `LifeScreen`) diente als
Referenz für die Netzwerk-Initialisierung; die FTP-Wurzel, die Pfadvalidierung und der
Upload-Mechanismus wurden für Dexed816 neu bzw. strenger umgesetzt.



Global ist `core.autocrlf=true` gesetzt; das macht die Makefiles der Submodule zu
CRLF und bricht den Build. Deshalb:

```powershell
git config core.autocrlf false
git submodule foreach --recursive "git config core.autocrlf false"
```

## Nächste Schritte (noch offen)

- Image v0.4.0 auf die SD-Karte schreiben, `wpa_supplicant.conf` + `minidexed.ini` anlegen,
  WLAN/DHCP/FTP auf dem Pi 3 A+ testen (FTP-Client im gleichen LAN, Ton läuft weiter)
- Danach: Synth_Dexed 2.0 integrieren (fester Pin `0dfa716f…`)
- GPL-3.0-Lizenztext (`LICENSE`) für Dexed816 ergänzen (Circle ist GPL-3.0)
