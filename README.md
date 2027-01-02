# Dexed816

Quellenbasis und Dokumentation für **Dexed816** – eine 6-OP-FM-Synth-Anwendung
(Raspberry Pi, bare metal) auf Basis der beiden Open-Source-Projekte
[Circle](https://github.com/rsta2/circle) und
[Synth_Dexed](https://codeberg.org/dcoredump/Synth_Dexed).

Stand: **2027-01-02** – v0.5.8: Circle-Bare-Metal-Start, SSD1306-Statusanzeige über
I²C, 440-Hz-Testton über I²S/PCM5102, WLAN, FatFs-SD-Karte und FTP-Server sowie
(ab v0.5.0) die anwendungsunabhängige Konfiguration (`hardware.ini`, `ftp.ini`),
Displaygeometrie aus der Konfiguration und der KY-040-Drehgeber mit einer generischen
Eingabeschicht (inkl. Shortcut „Drücken und Drehen") und Eingabetest-Anzeige.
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
src/config/hardwareconfig.*  hardware.ini lesen (nur lesen, nie schreiben)
src/config/ftpconfig.*       ftp.ini lesen (nur lesen, nie schreiben)
src/input/inputevent.h       generische Ereignisse (TInputEvent)
src/input/eventqueue.h       ISR->Task-Ringpuffer (sperrfrei)
src/input/ky040input.*       KY-040: Quadratur, Entprellung, Gesten, Shortcut
src/input/inputtask.*        Eingabe-Task (2 ms), verteilt die Ereignisse
src/inputtest.*              Eingabetest-Anzeige (Empfänger der Ereignisse)
src/net/netmanager.*    WLAN-Gerät + CNetSubSystem + WPA-Supplicant
src/net/nettask.*       Netzwerk-Task (Status, DHCP, FTP-Start)
src/net/ftpserver.*     FTP-Listener (Port 21, max. 1 Client)   [Basis: mt32-pi]
src/net/ftpworker.*     FTP-Session und Dateioperationen        [Basis: mt32-pi]
src/net/ftppath.*       Pfadnormalisierung/-validierung, Denylist
src/net/netlog.*        Diagnose-Log SD:/system.log
config/              circle-config.mk, hardware.ini.sample, ftp.ini.sample,
                     wpa_supplicant.conf.sample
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
| `firmware/brcmfmac43430-sdio.bin`, `.txt`, `.clm_blob` | WLAN-Firmware CYW43430 (Pi 3 B, Zero W), ab v0.5.8 im CI-Artefakt |
| `firmware/brcmfmac43455-sdio.raspberrypi,5-model-b.*` | WLAN-Firmware Raspberry Pi 5 (gleicher Inhalt) |
| `wpa_supplicant.conf` | **vom Anwender** aus `wpa_supplicant.conf.sample` erstellt (SSID/Passwort) |
| `hardware.ini` | **vom Anwender** aus `hardware.ini.sample` erstellt (Display, Drehgeber, Taster, Netzwerk-Grundeinstellungen); für den DT-DX gibt es `hardware_DT-DX.ini.sample` |
| `ftp.ini` | **vom Anwender** aus `ftp.ini.sample` erstellt (FTP-Server an/aus, Zugangsdaten, mDNS) |
| `system.log` | wird bei Bedarf von Dexed816 angelegt (Diagnose, siehe unten) |

Die früheren Dateinamen `minidexed.ini` und `dexed816.ini` werden **ab v0.5.0 nicht mehr
gelesen** (keine Übergangsunterstützung, siehe „Migration von v0.4.x").

Keine weitere Device-Tree-Datei nötig: die gepinnte Firmware enthält für den
Raspberry Pi 3 keine separate `bcm2710-rpi-3-a-plus.dtb`, Circle nutzt die im
`start.elf` eingebaute DTB.

Es wird **keine** `cmdline.txt` ausgeliefert. Die UART (GPIO14/GPIO15) bleibt
unangetastet und ist für die spätere MIDI-Kommunikation reserviert.

### Diagnoseanzeige: SSD1306 über I²C

| Parameter | Wert |
|---|---|
| Controller | SSD1306, 128 × 32 Pixel, I²C-Adresse **0x3C** (ab v0.5.0 aus `hardware.ini`: `SSD1306LCDI2CAddress`, `SSD1306LCDWidth`, `SSD1306LCDHeight`, `SSD1306LCDRotate`) |
| Verdrahtung | SDA = GPIO2 (Pin 3), SCL = GPIO3 (Pin 5) |
| Circle-Treiber | `CI2CMaster(1, FALSE, 0)` → I²C-Gerät 1, Konfiguration 0 = GPIO2/GPIO3 (Pi 2/3/4); Takt ab v0.5.2 **400 kHz** (`SSD1306LCDClock`), automatischer Rückfall auf 100 kHz, wenn das Display bei 400 kHz nicht antwortet |
| Anzeige | `CSSD1306Display` + `CTerminalDevice` mit **`Font8x12`** (Zeichenzelle 8 × 15 px → 16 Spalten, 2 Zeilen bei 128 × 32) |

Ab v0.5.0 wird die Konfiguration **vor** dem Display gelesen (Bootreihenfolge: I²C →
SD-Karte + `hardware.ini`/`ftp.ini` → Display/Terminal → Audio → Eingabe → Netzwerk),
weil Adresse, Größe und Drehung aus `hardware.ini` kommen. Fehlt die Datei oder enthält
sie ungültige Werte, gelten die Vorgabewerte (128 × 32, 0x3C, Drehung 0) – das Display
verhält sich dann wie in v0.4.x. Unterstützt der Circle-Treiber einen Wert nicht
(`SSD1306LCDWidth` ≠ 128, `SSD1306LCDHeight` ∉ {32, 64}, `SSD1306LCDRotate` ∉ {0, 180},
`SSD1306LCDMirror` ≠ 0), wird der Vorgabewert verwendet bzw. der Wert ignoriert und
in `SD:/system.log` vermerkt (`CFG: corrected values: …`).

Ablauf der Initialisierung (jede Meldung erscheint erst nach dem erfolgreichen Schritt):

```
DEXED816 BOOT   /  Circle OK        (Circle initialisiert, I²C + Display arbeiten)
DEXED816 BOOT   /  I2C OK
Dexed816 0.5.8  /  SSD1306 READY
Dexed816 0.5.8  /  I2S START...
Dexed816 0.5.8  /  I2S ACTIVE
Dexed816 0.5.8  /  440Hz TEST       (danach 1-Hz-Heartbeat der Act-LED)
```

Zum Font: `CTerminalDevice` nutzt standardmäßig `Font8x16` – dessen Zeichenzelle ist
wegen `extra_height = 3` **19 px** hoch, in 32 px Höhe passt also nur **eine** Zeile
(jedes `\n` scrollt die erste Zeile weg). Deshalb ist `Font8x12` (Zelle 8 × 15 px)
fest eingestellt: bei 128 × 32 sind das 16 Spalten und 2 Zeilen (30 von 32 px genutzt),
bei 128 × 64 vier Zeilen. `LCDColumns`/`LCDRows` werden auf die tatsächliche
Terminalgröße geklemmt.

Schlägt ein Schritt fehl, ist noch kein Ausgabemedium verfügbar; der Fehler wird
über die **Act-LED** signalisiert (n Blinks, dann 1,5 s Pause, endlos).
Ab dem Audio-Schritt ist das Display bereits aktiv: dann wird der Fehler zusätzlich in
Zeile 2 angezeigt (`I2S ALLOC FAIL`, `I2S QUEUE FAIL`, `I2S START FAIL`,
`I2S STOPPED`, `GPIO INIT FAIL`, `ENCODER FAIL`).

| Blinks | Fehlgeschlagener Schritt |
|---|---|
| 1 | `CI2CMaster::Initialize()` (I²C-Controller) |
| 2 | kein ACK auf der konfigurierten Adresse (Display nicht gefunden / Verdrahtung) |
| 3 | `CSSD1306Display::Initialize()` (SSD1306-Kommando abgelehnt) |
| 4 | `CTerminalDevice::Initialize()` (Speicher/Terminal) |
| 5 | `CI2SSoundBaseDevice` nicht anlegbar oder `AllocateQueue()` fehlgeschlagen |
| 6 | `CI2SSoundBaseDevice::Start()` fehlgeschlagen (Clock/DMA) |
| 7 | `IsActive()` im Betrieb unerwartet FALSE (I²S/DMA gestoppt) |
| 8 | `CGPIOManager::Initialize()` fehlgeschlagen (Drehgeber-Interrupts, ab v0.5.0) |
| 9 | Drehgeber ließ sich nicht initialisieren (ab v0.5.0) |
| 10 | `CHD44780Device::Initialize()` fehlgeschlagen (ab v0.5.5) |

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
Circle sysinit → I2C → SD-Karte (SDHOST) + hardware.ini/ftp.ini → SSD1306 → I2S/440 Hz
              → Input-Task (KY-040, ab v0.5.0)
              → Net-Task: CBcm4343Device (FW aus SD:/firmware/) → CNetSubSystem (DHCP)
              → CWPASupplicant (SD:/wpa_supplicant.conf) → DHCP-IP → FTP-Server (Port 21)
```

| Komponente | Wert |
|---|---|
| WLAN-Gerät | `CBcm4343Device("SD:/firmware/")`; Firmware: CYW43455 (Pi 3 A+/B+, Pi 4) + Pi-5-Variante, ab v0.5.8 auch CYW43430 (Pi 3 B, Zero W) |
| Netzwerk | `CNetSubSystem(…, NetDeviceTypeWLAN)`, DHCP (oder statisch), Hostname aus INI |
| Authentifizierung | `CWPASupplicant("SD:/wpa_supplicant.conf")` (Circle-Format, Datei vom Anwender) |
| SD-Karte | `CEMMCDevice` (auf Pi 3 standardmäßig **SDHOST**, EMMC bleibt für WLAN-SDIO) + `f_mount("SD:")` + FatFs (`FF_USE_LFN 3`, `FF_FS_REENTRANT 1`) |
| FTP | Port **21**, PASV-Port **9000** (fest), max. **1** Client, Idle-Timeout 60 s; `LIST` im **UNIX-`ls -l`-Format** (passend zu `SYST UNIX Type: L8`, wird von FileZilla und Total Commander erkannt) |
| Audio | Queue **1000 ms** (`AllocateQueue(1000)`), Nachfüllung alle 50 ms per `CScheduler::MsSleep`, `Yield()` in allen Transfer-Schleifen |

**Konfiguration** – ab v0.5.0 aufgeteilt in `SD:/hardware.ini` (Netzwerk-Grundeinstellungen,
Display, Drehgeber, Taster) und `SD:/ftp.ini` (FTP-Server, Zugangsdaten, mDNS). Beide werden
nur gelesen, nie von Dexed816 geschrieben. Vollständige Schlüsselliste:
siehe „Konfigurationsdateien (ab v0.5.0)" und die Sample-Dateien `config/hardware.ini.sample`
und `config/ftp.ini.sample`.

| Parameter | Datei | Default | Bedeutung |
|---|---|---|---|
| `NetworkEnabled` | `hardware.ini` | 0 | 1 = WLAN/DHCP/FTP starten |
| `NetworkType` | `hardware.ini` | `wlan` | `wlan` implementiert; `ethernet` vorbereitet, nicht implementiert |
| `NetworkDHCP` | `hardware.ini` | 1 | 1 = DHCP, 0 = statische Adresse |
| `NetworkHostname` | `hardware.ini` | `dexed816` | Hostname für DHCP |
| `NetworkIPAddress` / `NetworkSubnetMask` / `NetworkDefaultGateway` / `NetworkDNSServer` | `hardware.ini` | – | nur bei `NetworkDHCP=0` |
| `NetworkFTPEnabled` | `ftp.ini` | 0 | 1 = FTP-Server starten |
| `FTPUsername` / `FTPPassword` | `ftp.ini` | – | **beide Pflicht**; fehlt eines → kein FTP-Start (`FTP NO CRED`). Diese Werte werden **ausschließlich** aus `ftp.ini` gelesen |
| `NetworkMDNSEnabled` | `ftp.ini` | 0 | 1 = `_ftp._tcp` per `CmDNSPublisher` ankündigen |

**Sicherheit (wichtig):** FTP überträgt Benutzername, Passwort und Daten **unverschlüsselt**.
Nur für ein vertrauenswürdiges lokales Netz gedacht – **keine Portweiterleitung ins Internet**.
- Kein anonymer Zugang; ohne Benutzer/Passwort startet der Server nicht.
- Wurzelverzeichnis ist ausschließlich `SD:` (keine Volume-Navigation, kein Zugriff auf andere Laufwerke).
- Pfadvalidierung vor jeder Dateioperation: `..` wird aufgelöst und am SD-Root abgeschnitten,
  `:`, `\`, Steuerzeichen und überlange Namen werden abgelehnt → kein Ausbruch aus `SD:`.
- **Geschützte Dateien** (in jedem Verzeichnis, Groß/Kleinschreibung egal): `wpa_supplicant.conf`,
  `ftp.ini` sowie die **alten** Namen `dexed816.ini` und `minidexed.ini` (sie werden nicht mehr
  gelesen, können aber noch Zugangsdaten enthalten) → **kein Download, kein SIZE, kein Umbenennen,
  kein Löschen, nicht in LIST/NLST**. Upload ist erlaubt (atomar, siehe unten).
  `hardware.ini` enthält **keine** Zugangsdaten und ist ein normales, frei zugängliches File.
- **Atomarer Upload:** Daten gehen in `<ziel>.dxpart`, danach `f_sync`/`f_close`, erst dann wird die
  vorhandene Zieldatei gelöscht und die Temp-Datei umbenannt. Bei Abbruch/Fehler bleibt das Original
  unverändert, die `.dxpart`-Datei wird entfernt und nie in Listings gezeigt.
- Passwörter erscheinen weder auf dem Display noch in Logs.
- **Wichtig für die Puffergrößen (Circle-Eigenheit):** `CSocket::Receive()` wirft den Rest
  eines empfangenen TCP-Segments weg, wenn der übergebene Puffer kleiner als das Segment
  ist (MSS 1460 B). Deshalb sind alle Empfangspuffer des FTP-Servers **2048 Bytes**
  (`m_DataBuffer`, Kommando- und Kontrollpuffer) – mit 512 B wurden vorher ~65 % der
  Upload-Daten verworfen (12,3 MB gesendet → 4,3 MB gespeichert).

**`hardware.ini` per FTP kopieren (ab v0.5.0):**
1. `ftp.ini.sample` auf die SD-Karte kopieren, in `ftp.ini` umbenennen und
   `NetworkFTPEnabled=1`, `FTPUsername` und `FTPPassword` eintragen.
2. Neu starten. Dexed816 liest die Zugangsdaten ausschließlich aus `ftp.ini`; `hardware.ini`
   ist ein normales Konfigurationsfile: **sichtbar in LIST/NLST, Download (RETR), SIZE,
   Umbenennen, Löschen und atomarer Upload** sind erlaubt – also mit Total Commander oder
   FileZilla einfach kopierbar. `ftp.ini` und `wpa_supplicant.conf` bleiben geschützt.
3. In `hardware.ini` stehen **keine** FTP-Zugangsdaten (dort werden sie auch nicht gelesen).

Hinweis: Die Schutz-Entscheidung fällt **beim Start**. Lädt man `ftp.ini` erst während einer
FTP-Sitzung hoch, bleibt der FTP-Server bis zum nächsten Neustart aus.
Fehlt `ftp.ini`, bleibt der FTP-Server aus (`FTP OFF`) – es gibt keinen Ersatzpfad.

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
Ab v0.5.0 wird **jeder** dieser Zustände zusätzlich in `SD:/system.log` geschrieben
(`NET: <Zeile 1> / <Zeile 2>`), denn mit aktivem Drehgeber gehört das Display der
Eingabetest-Anzeige (siehe dort).

**Bekannte Einschränkungen:**
- Nur **WLAN** ist implementiert; Ethernet (Pi 4/5 `CBcm54213Device`, USB-LAN78xx) ist in
  Circle vorhanden, aber hier nicht eingebunden und nicht getestet.
- WLAN-Firmware für CYW43430 (Pi 3 B, Zero W) ist ab v0.5.8 enthalten; CYW43436 (Pi Zero 2 W) noch nicht.
- Der erste WLAN-Init blockiert kurz (Firmware-Upload über SDIO); die 1000-ms-Audio-Queue
  überbrückt das. Ein einzelner Knackser beim allerersten Boot ist möglich.
- FTP ist unverschlüsselt (siehe oben) und auf einen Client begrenzt.
- mDNS ist optional und standardmäßig aus.

**Diagnose (ab v0.4.1, Logdatei ab v0.5.0 `system.log`, erweitert in v0.5.1/0.5.2):**
- `SD:/system.log` – wird bei jedem **Kaltstart gelöscht** (ab v0.5.2) und neu geschrieben,
  enthält also nur die aktuelle Sitzung:
  - **Bootvorgang** (ab v0.5.1): `BOOT: Dexed816 0.5.8`, `BOOT: I2C master and SD card
    mounted (SD:/)`, `CFG: hardware.ini loaded` / `… missing, using the defaults`,
    `CFG: ftp.ini loaded` / `… missing, FTP disabled`, `BOOT: display 128x32 @ 0x3c rot 0,
    400000 Hz, terminal 16x2, text 16x2`,
    `BOOT: I2S started (48000 Hz, queue 1000 ms, chunk 7680)`,
    `INPUT: encoder CLK=10 DT=9 SW=11 detents=4 dbl=220 ms long=280 ms`,
    `BOOT: network task started (wlan)`, `BOOT: ready, audio running`.
    Mit HD44780 statt der SSD1306-Zeile (ab v0.5.5):
    `BOOT: HD44780 16x2 parallel (EN=17 RS=27 RW=16 D4..D7=22,23,24,25)` oder
    `BOOT: HD44780 16x2 I2C address 0x27, 100000 Hz`; ohne Display:
    `CFG: no display configured (SSD1306 address 0)`.
  - **Eingabe-Ereignisse** (ab v0.5.1): Gesten und Shortcuts sofort (`INPUT: CLICK`,
    `INPUT: DOUBLE`, `INPUT: LONG`, `INPUT: SHORT-L`, `INPUT: SHORT-R`, `INPUT: PRESS`,
    `INPUT: RELEASE`), Drehungen als Summenzeile pro Sekunde
    (`INPUT: rot L=<n> R=<n> lost=<n>`). `lost` zählt Schritte, die nicht mehr in den
    64er-Puffer passten.
  - **Netzwerkzustände** (`NET: …`), **korrigierte Konfigurationswerte**
    (`CFG: corrected values: …`).
  - **Circle-Logger** (ab v0.5.7): jede Logger-Zeile landet als `LOG: <Modul>: <Text>`
    in der Datei, z. B. `LOG: wlan: ether4330: no response to sdio access: ocr = 0` oder
    `LOG: kernel: assertion failed: s->stackptr < ERROR_STACK_SIZE`. Dafür steht der
    Logger auf `LogDebug` (dadurch sind auch die Meldungen des WLAN-/Plan-9-Treibers
    sichtbar, die vorher nur auf `LogDebug` ausgegeben und verworfen wurden).
  - **Fehlende/falsche WLAN-Firmware** sieht so aus (Beispiel CYW43430-Gerät):
    `LOG: wlan: ether4330: chip 43430 rev 1 type 1` → `File: SD:/firmware/brcmfmac43430-sdio.bin`
    → `File does not exist` → `can't find …` → SDIO-Timeouts (`I/O error`) → am Ende
    `assertion failed: s->stackptr < ERROR_STACK_SIZE`. Die Assertion verdeckt nur den
    ersten Fehler; die Chip-Angabe in der ersten Zeile sagt, welche Dateien gebraucht
    werden (43430 = Pi 3 B / Zero W, 43455 = Pi 3 A+/B+ / Pi 4).
  - **Audio-Stall-Ereignisse** immer (`AUDIO STALL: <n> of 48000 frames in queue`).
  - Der komplette FTP-Dialog nur mit `NetworkDebug=1` (`<` = Kommando vom Client,
    `>` = Antwort; `PASS` wird maskiert).
- Ein `AUDIO STALL`-Eintrag bedeutet: die Sound-Queue lief leer (Software-Störung,
  z. B. ein Task hat zu lange blockiert). **Kein** Eintrag trotz Knacksen deutet auf
  Datenkorruption oder ein elektrisches Problem hin (z. B. WLAN-Stromspitzen auf der
  Versorgung des PCM5102).
- Gegenprobe: `NetworkEnabled=0` in `hardware.ini` und neu starten. Knackst es dann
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

## Konfigurationsdateien (ab v0.5.0)

Drei Dateien im Wurzelverzeichnis der SD-Karte, alle vom Anwender gepflegt und von
Dexed816 **nur gelesen** (nie geschrieben, nie umbenannt, nie neu erzeugt):

| Datei | Inhalt | Vorlage |
|---|---|---|
| `hardware.ini` | Hardware und Gerät: Display, Drehgeber, Taster, Netzwerk-Grundeinstellungen | `config/hardware.ini.sample` |
| `ftp.ini` | nur FTP: Server an/aus, Zugangsdaten, mDNS | `config/ftp.ini.sample` |
| `wpa_supplicant.conf` | nur WLAN (SSID/Passwort), Format von wpa_supplicant | `config/wpa_supplicant.conf.sample` |

Eine `global.ini` gibt es in Dexed816 **nicht** (sie wird nicht gelesen und in dieser
Phase nicht eingeführt).

### `hardware.ini` – alle Schlüssel

| Schlüssel | Default | Bedeutung / gültige Werte |
|---|---|---|
| `LCDEnabled` | 0 | 1 = HD44780-Zeichen-LCD statt SSD1306 (Werte wie DreamDexed) |
| `LCDPinEnable` | 4 | GPIO Enable (E) des HD44780 (nur bei parallelem Anschluss) |
| `LCDPinRegisterSelect` | 27 | GPIO Register Select (RS) |
| `LCDPinReadWrite` | 0 | GPIO Read/Write (RW); 0 = nicht angeschlossen (auf GND) |
| `LCDPinData4` / `LCDPinData5` / `LCDPinData6` / `LCDPinData7` | 22 / 23 / 24 / 25 | GPIO Datenleitungen (4-Bit-Modus) |
| `LCDI2CAddress` | `0x00` | `0x00` = parallel (GPIO-Pins), sonst I²C-Adresse eines Backpacks (z. B. `0x27`) |
| `SSD1306LCDI2CAddress` | `0x3c` | I²C-Adresse des SSD1306 (Hex erlaubt); `0x3c`/`0x3d`, **`0x00` = kein SSD1306**, sonst Vorgabe |
| `SSD1306LCDWidth` | 128 | Pixel; der Circle-Treiber kann nur 128 (anderer Wert → 128) |
| `SSD1306LCDHeight` | 32 | Pixel; 32 oder 64 (anderer Wert → 32) |
| `SSD1306LCDRotate` | 0 | Grad; 0 oder 180 (anderer Wert → 0) |
| `SSD1306LCDMirror` | 0 | **nicht unterstützt**; 1 wird ignoriert und im Log vermerkt |
| `SSD1306LCDClock` | 400000 | I²C-Takt: `400000` (schnell, ~12 ms pro Bild) oder `100000` (~46 ms); antwortet das Display nicht mit 400 kHz, fällt Dexed816 automatisch auf 100 kHz zurück |
| `LCDColumns` | 16 | Zeichen pro Zeile; auf die Terminalbreite geklemmt (128 px / 8 px = 16) |
| `LCDRows` | 2 | Zeilen; auf die Terminalhöhe geklemmt (32 px / 15 px = 2, bei 128 × 64 = 4) |
| `EncoderEnabled` | 0 | 1 = Drehgeber + Eingabetest-Anzeige aktiv |
| `EncoderPinClock` | 10 | GPIO CLK (Kanal A); 0…27 |
| `EncoderPinData` | 9 | GPIO DT (Kanal B); 0…27, darf nicht gleich `EncoderPinClock` sein |
| `EncoderResolution` | `full` | `full`, `half`, `quarter`; anderer Wert → `full` |
| `ButtonPinPrev` / `ButtonPinNext` | 0 | GPIO; 0 = Taste nicht verwendet |
| `ButtonPinBack` / `ButtonPinSelect` / `ButtonPinHome` | 11 | GPIO; beim KY-040 alles der Encoder-Taster |
| `ButtonPinShortcut` | 11 | GPIO des Tasters, der eine Drehung zum Shortcut macht (**keine** Aktion) |
| `ButtonActionPrev` / `ButtonActionNext` | (leer) | Aktionsname für die Anwendungsebene (`click`, `doubleclick`, `longpress`, `dec`, `inc`, leer) |
| `ButtonActionBack` | `longpress` | wie oben |
| `ButtonActionSelect` | `click` | wie oben |
| `ButtonActionHome` | `doubleclick` | wie oben |
| `DoubleClickTimeout` | 220 | ms; kleiner als 20 → 20 |
| `LongPressTimeout` | 280 | ms; kleiner als `DoubleClickTimeout` → auf diesen Wert angehoben |
| `NetworkEnabled` | 0 | 1 = WLAN/DHCP/FTP starten |
| `NetworkType` | `wlan` | `wlan`; `ethernet` vorbereitet, nicht implementiert |
| `NetworkDHCP` | 1 | 1 = DHCP, 0 = statische Adresse |
| `NetworkHostname` | `dexed816` | Hostname für DHCP/mDNS |
| `NetworkIPAddress` / `NetworkSubnetMask` / `NetworkDefaultGateway` / `NetworkDNSServer` | (0) | nur bei `NetworkDHCP=0` |
| `NetworkDebug` | 0 | 1 = ausführliches FTP-Log in `SD:/system.log` |

FTP-Zugangsdaten stehen **ausschließlich** in `ftp.ini` – in `hardware.ini` werden sie nicht
gelesen (und sollen dort auch nicht stehen).

Die `ButtonAction*`-Namen werden gelesen und gespeichert; die generische Eingabeschicht
meldet unabhängig davon **alle** Gesten. Welche Bedeutung ein Ereignis hat, legt später
die Anwendung fest (in dieser Phase: die Eingabetest-Anzeige).

### `ftp.ini` – alle Schlüssel

| Schlüssel | Default | Bedeutung |
|---|---|---|
| `NetworkFTPEnabled` | 0 | 1 = FTP-Server starten |
| `FTPUsername` | (leer) | Login; **Pflicht** |
| `FTPPassword` | (leer) | Passwort; **Pflicht** (fehlt eines → `FTP NO CRED`) |
| `NetworkMDNSEnabled` | 0 | 1 = `_ftp._tcp` per mDNS ankündigen |

### Validierung und Protokollierung

Ungültige Werte führen **nie** zu einer fehlerhaften Initialisierung: sie werden durch den
dokumentierten Vorgabewert ersetzt (bzw. geklemmt/ignoriert) und in `SD:/system.log` unter
`CFG: corrected values: …` aufgeführt. Passwörter werden nie geloggt und nie angezeigt.

### Migration von v0.4.x (strikt, kein Fallback)

Die alten Dateinamen werden **nicht mehr gelesen** – es gibt bewusst keine
Übergangsunterstützung. Auf der SD-Karte:

1. `minidexed.ini` → in `hardware.ini` umbenennen. Danach die neuen Schlüssel aus
   `config/hardware.ini.sample` ergänzen (Display, Encoder, Taster).
2. `dexed816.ini` → in `ftp.ini` umbenennen und **`NetworkFTPEnabled=1` ergänzen**
   (der Schalter stand bisher in `minidexed.ini`).
3. `NetworkMDNSEnabled` aus `hardware.ini` nach `ftp.ini` verschieben (falls genutzt).
4. Neu starten. Ohne `ftp.ini` bleibt der FTP-Server aus (`FTP OFF`), ohne
   `hardware.ini` bleibt das Netzwerk aus (Vorgabewerte).

Die alten Dateien können gelöscht werden; solange sie auf der Karte liegen, bleiben sie
über FTP gesperrt (sie können Zugangsdaten enthalten) – nur der Zugriff auf der SD-Karte
direkt ist möglich.

## HD44780 (ab v0.5.5)

Neben dem SSD1306 kann ein **HD44780-Zeichen-LCD** (16 × 2, 20 × 4 …) verwendet werden –
parallel an GPIO oder über ein I²C-Backpack (PCF8574). Die Schlüsselnamen und Vorgabewerte
entsprechen **DreamDexed** (`Banana71/DreamDexed`, Branch `LifeScreen`,
`hwconfig/DT-DX.override`), damit eine vorhandene Konfiguration übernommen werden kann:

```ini
# HD44780 LCD
LCDEnabled=1
LCDPinEnable=17
LCDPinRegisterSelect=27
LCDPinReadWrite=16
LCDPinData4=22
LCDPinData5=23
LCDPinData6=24
LCDPinData7=25
LCDI2CAddress=0x00
```

- `LCDEnabled=1` → das HD44780 ist das Display, der SSD1306 wird **nicht** benutzt
  (zusätzlich `SSD1306LCDI2CAddress=0x00` setzen, wie in DreamDexed).
- `LCDI2CAddress=0x00` → **parallel** (4-Bit-Modus, Pins aus `LCDPinData4…7`, `LCDPinEnable`,
  `LCDPinRegisterSelect`, optional `LCDPinReadWrite`; `0` = RW nicht angeschlossen).
- `LCDI2CAddress=0x27` (o. ä.) → **I²C-Backpack**; die Pin-Schlüssel werden dann ignoriert,
  der I²C-Takt wird auf 100 kHz gesetzt.
- Geometrie kommt aus `LCDColumns`/`LCDRows` (max. 40 × 4, wie im Circle-Treiber);
  Vorgabe 16 × 2. Die Zeilen werden auf volle Breite gepolstert, der Auto-Page-Modus
  verhindert das Scrollen (wie beim SSD1306).
- Treiber: Circles `CHD44780Device` (`addon/display`), Display-Ausgabe über `CStatusDisplay`
  (dieselbe Schnittstelle wie beim SSD1306 – `CDevice`, nicht mehr `CTerminalDevice`).

**Kein Konflikt mit dem WLAN:** Die HD44780-Pins (GPIO 22–25 in der Standard- und
DT-DX-Verdrahtung) kollidieren **nicht** mit dem On-Board-WLAN. Circles WLAN-Treiber
(`addon/wlan/ether4330.c`, `sdioinit()`) verbindet das WLAN auf dem Raspberry Pi 3/4 mit
**GPIO 34–39** (ALT3) und auf dem Pi 5 mit GPIO 28 (Power) und 30–35. Display und
WLAN/FTP laufen daher gleichzeitig – genau wie in DreamDexed (dort werden LCD und
Netzwerk einfach nacheinander initialisiert, ohne Sonderbehandlung).

> Korrektur gegenüber v0.5.5: Dort stand fälschlich, das WLAN belege GPIO 22–27. Das
> stammt aus Circles *altem* `CEMMCDevice(SDCardExternal)`-Pfad („SDCardExternal // at
> GPIO22..27"), den der WLAN-Treiber in Circle 51.1.1 nicht mehr benutzt.

Für den DT-DX liegt eine fertige Vorlage bei: **`config/hardware_DT-DX.ini.sample`**
(HD44780 an 17/27/16/22–25, Encoder GPIO 6/5, Taste 26, `DoubleClickTimeout=250`,
`LongPressTimeout=280`, `NetworkEnabled=1`).

## GPIO-Belegung und KY-040 (ab v0.5.0)

| Funktion | GPIO | Anmerkung |
|---|---|---|
| SSD1306 SDA / SCL | 2 / 3 | I²C1 (`CI2CMaster(1, FALSE, 0)`) |
| KY-040 CLK (A) | 10 | neu, `GPIOModeInputPullUp` |
| KY-040 DT (B) | 9 | neu, `GPIOModeInputPullUp` |
| KY-040 SW | 11 | neu, = `ButtonPinShortcut` |
| MIDI UART | 14 / 15 | **reserviert**, nicht initialisiert, kein Debug |
| I²S BCLK / LRCLK / DOUT | 18 / 19 / 21 | PCM5102 |
| WLAN SDIO | 34–39 | Circle `addon/wlan/ether4330.c` (ALT3), Pi 5: GPIO 28 + 30–35 |
| SD-Karte (SDHOST) | 48–53 | Circle `CEMMCDevice` |

**Konfliktprüfung:** GPIO 9/10/11 sind auf dem 40-Pin-Header `SPI0` (MISO/MOSI/SCLK) –
im Projekt ist kein SPI-Gerät vorgesehen; SD-Karte (SDHOST 48–53), WLAN (SDIO 34–39),
I²C (2/3), I²S (18–21) und MIDI (14/15) bleiben unberührt. Ein HD44780 an GPIO 22–25
(Standard-/DT-DX-Verdrahtung) kollidiert **nicht** mit dem WLAN (siehe „HD44780 (ab v0.5.5)").

**Verdrahtung KY-040 (nur 3,3 V!):** VCC → Pin 1 (3,3 V), GND → Pin 6, CLK → GPIO10
(Pin 19), DT → GPIO9 (Pin 21), SW → GPIO11 (Pin 23). Der Raspberry Pi ist **nicht**
5 V-tolerant – das Modul darf niemals mit 5 V versorgt oder an 5 V betrieben werden.
Die 10-kΩ-Pull-ups des Moduls nach VCC sind ausreichend; zusätzlich schaltet Circle die
internen (~50 kΩ) Pull-ups ein (`GPIOModeInputPullUp`).

## Eingabeschicht (ab v0.5.0)

Aufbau (anwendungsunabhängig, keine Menüs, keine Synthesizer-Kenntnisse):

```
GPIO-Interrupt (CLK/DT)  →  Quadraturtabelle  →  Ringpuffer (sperrfrei)
        ↓                                              ↓
   nur Pegel lesen,          CKY040Input::Process()  (Task, alle 2 ms)
   keinen Log/Display        → Auflösung, Entprellung, Gesten, Shortcut
                                                      ↓
                              TInputEvent  →  CInputEventHandler (Anwendung)
```

- **ISR**: liest CLK/DT, 4-Bit-Quadraturtabelle (wie Circle `addon/sensor/ky040.cpp`,
  Tabelle übernommen), legt ±1 in einen Ringpuffer. Kein Timer, kein Log, kein Display.
- **`Process()`** (Task-Kontext, alle 2 ms über `CInputTask`): Schritte zählen,
  Auflösung, Tasterabtastung mit 20 ms Entprellung, Gesten-Zeitlogik, Shortcut.
- **Ereignisse (`TInputEvent`)**: `RotateLeft`, `RotateRight`, `ShortcutLeft`,
  `ShortcutRight`, `Press`, `Release`, `Click`, `LongPress`, `DoubleClick`.

| `EncoderResolution` | Gültige Quadraturübergänge pro Ereignis | Ereignisse pro Rastung |
|---|---|---|
| `full` (Vorgabe) | 4 | 1 |
| `half` | 2 | 2 |
| `quarter` | 1 | 4 |

Der Akkumulator behält Reste (kein Verlust bei `half`/`quarter`) und summiert die Schritte
vorzeichenrichtig: das Kontaktprellen des KY-040 hebt sich dabei selbst auf (ab v0.5.1;
bis v0.5.0 setzte ein Richtungswechsel den Zähler auf 0 und verschluckte damit fast jede
Rastung). Der Ringpuffer zwischen Interrupt und Task fasst 64 Schritte.

**Kollisionen beider Kanäle (ab v0.5.2):** Ändern sich CLK und DT innerhalb einer
Interrupt-Latenz gleichzeitig (zwei Übergänge auf einmal, z. B. bei sehr schnellem Drehen
oder Prellen), kann die Quadraturtabelle die Richtung nicht auflösen. Dieser Sprung wird
jetzt als **zwei Schritte in Richtung des letzten gültigen Schritts** gezählt, statt den
Schritt zu verwerfen (bis v0.5.1 ging er verloren).

**Tastergesten** (Zeiten aus `hardware.ini`): `Press`/`Release` werden nach 20 ms
Entprellung gemeldet. `Click` entsteht erst, wenn die Taste losgelassen wurde **und** das
`DoubleClickTimeout`-Fenster ohne zweiten Druck abgelaufen ist (wie DreamDexed, d. h. ein
Klick wird um bis zu `DoubleClickTimeout` verzögert). Zwei Drücke innerhalb des Fensters
ergeben beim zweiten Loslassen genau einen `DoubleClick` (kein `Click`). Nach
`LongPressTimeout` im gedrückten Zustand entsteht genau ein `LongPress`; beim Loslassen
folgt dann kein `Click`.

**Shortcut (Drücken und Drehen)** – Verhalten wie DreamDexed
(`Banana71/DreamDexed`, Branch `LifeScreen`, `src/userinterface.cpp` /
`src/uibuttons.cpp`):

| Bedienung | Ergebnis |
|---|---|
| Drehen, Taste nicht gedrückt | `RotateLeft` / `RotateRight` |
| Taste halten und drehen | `ShortcutLeft` / `ShortcutRight`; der Tastendruck ist **verbraucht** |
| Loslassen nach Shortcut | nur `Release` – **kein** `Click`, kein `LongPress`, kein `DoubleClick` |
| Halten über `LongPressTimeout` ohne Drehen | `LongPress` (danach Drehen → weiterhin Shortcut) |
| Mehrere Drehungen bei gehaltener Taste | jede Drehung ein eigenes Shortcut-Ereignis |
| Loslassen mitten in einer Drehbewegung | die nächste Drehung ist wieder normal (`Rotate*`) |

DreamDexed erreicht das über `ResetButton(ButtonPinShortcut)` bei jeder Drehung mit
gedrückter Taste (`m_numClicks = 0`, Timer auf `longPressTimeout`) und behandelt die
Ereignisse als `MenuEventPressAndStepUp/Down` in `GlobalShortcutHandler()` /
`TGShortcutHandler()` / `OPShortcutHandler()`. Diese Menülogik ist Dexed-spezifisch und
wurde **nicht** übernommen – bei Dexed816 heißen die Ereignisse generisch
`ShortcutLeft`/`ShortcutRight`.

Bewusste Abweichungen zur Referenz: Verarbeitung im Task- statt im Interrupt-Kontext
(DreamDexed ruft den Handler direkt aus dem GPIO-Interrupt von `CKY040`) und kein
„120 s halten → Reboot".

## Eingabetest-Anzeige und Testanleitung (ab v0.5.0)

Mit `EncoderEnabled=1` übernimmt die Testanzeige das Display (der Netzwerkstatus geht
dann nach `SD:/system.log`). Sie ist nur ein Empfänger der Ereignisse und enthält keine
Hardware-Zugriffe:

```
ROT RIGHT 42        Zeile 1: letzte Drehrichtung, Drehzähler
RAW RELEASE         Zeile 2 (Seite A, 1,5 s): letztes rohes Tasterereignis
G:DBL S:LEFT         Zeile 2 (Seite B, 1,5 s): letzte Geste, letzter Shortcut
```

Die Anzeige wird nur dann neu geschrieben, wenn sich der Text geändert hat, und höchstens
alle **50 ms** (bei 400 kHz I²C, ~12 ms pro Bild) bzw. alle 200 ms (bei 100 kHz, ~46 ms).
Der komplette Frame geht in **einem** Terminal-`Write()` raus (Cursor Home, Zeile 1,
`ESC[2;1H`, Zeile 2) – also ein einziger I²C-Transfer ohne zwischenzeitliches Leerbild.
Ein `Clear` (wie bis v0.5.0) hätte ein schwarzes Zwischenbild erzeugt und sichtbar
geflackert (ca. 6 Hz).

**16 Zeichen pro Zeile (ab v0.5.3, korrigiert in v0.5.4):** Nach dem Terminal-Init
schaltet Dexed816 den **Auto-Page-Modus** ein (`ESC d +`). Damit springt der Cursor beim
Umbruch an den oberen Rand, statt zu scrollen – die 16. Spalte jeder Zeile ist damit
nutzbar (bis v0.5.2 blieb sie frei, weil ein Vollschreiben der Zeile die erste Zeile
weggescrollt hätte).

*Korrektur v0.5.4:* In v0.5.3 war die Escape-Sequenz als `"\x1Bd+"` geschrieben. Ein
Hex-Escape frisst aber alle folgenden Hexziffern, und `d` ist eine Hexziffer – daraus
wurde `0x1BD` (auf 0xBD abgeschnitten) plus `+`. Der Auto-Page-Befehl kam nie an, der
Umbruch scrollte die erste Zeile weg (Symptom: nur die zweite Zeile war sichtbar).
Jetzt korrekt als `"\x1B" "d+"` geschrieben.
Mit `Font8x12` (Zeichenzelle 8 × 15 px) sind auf 128 × 32 genau **16 × 2** Zeichen
möglich; das ist die kleinste gemeinsame Geometrie mit einem HD44780 (16 × 2).
DreamDexed kommt mit einem schmaleren Font (6 px) auf 128 × 32 auf 20–21 Zeichen – ein
entsprechender Fontwechsel wäre später über `CTerminalDevice` (z. B. `Font6x8`)
möglich, ändert aber die Zeilenhöhe (dann 4 Zeilen).

**Abweichung zu v0.5.0 (Trägheit):** Der Quadraturzähler wurde bei einem Richtungswechsel
komplett auf 0 gesetzt. Das Kontaktprellen des KY-040 erzeugt aber genau solche kurzen
+1/−1-Folgen, so dass fast jede Rastung verworfen wurde (fühlte sich wie ~2 Schritte/s an).
Ab v0.5.1 werden die Schritte nur noch vorzeichenrichtig aufsummiert – das Prellen hebt
sich von selbst auf (wie in Circles `CKY040` und in DreamDexed), und der Zählpuffer ist
64 Schritte groß, damit ein Display-Update (~50 ms) keine Schritte verliert.

**Manuelle Prüfung (Pi 3 A+ mit KY-040):**

1. `hardware.ini` + `ftp.ini` + `wpa_supplicant.conf` anlegen, KY-040 wie oben
   verdrahten, booten → 440-Hz-Ton läuft, Testanzeige erscheint.
2. **Drehen**: links/rechts → `ROT LEFT` / `ROT RIGHT`, Zähler läuft mit.
3. **Auflösung**: `EncoderResolution` auf `half` bzw. `quarter` setzen → 2 bzw. 4
   Ereignisse pro Rastung.
4. **Schnelldrehen**: 10 s zügig in beide Richtungen → Zähler passt zur Rastungszahl;
   `SD:/system.log` zeigt dazu `INPUT: rot L=… R=… lost=0` (keine verlorenen Schritte).
5. **Taster**: kurz → `RAW PRESS`/`RAW RELEASE`, danach `G:CLICK`; zweimal kurz →
   `G:DBL` (kein `CLICK` davor); ≥ 280 ms halten → `G:LONG`, Loslassen ohne `CLICK`.
6. **Shortcut**: Taste halten und drehen → `S:LEFT`/`S:RIGHT`, **kein** `CLICK`/`LONG`;
   mehrfach drehen → jedes Ereignis; loslassen → nur `RELEASE`.
7. **Display**: `SSD1306LCDHeight=64` → 4 Zeilen; `SSD1306LCDRotate=180` → gedreht;
   `SSD1306LCDWidth=64`, `SSD1306LCDHeight=48`, `SSD1306LCDMirror=1` → Anzeige startet
   normal, `CFG: corrected values` in `SD:/system.log`. `SSD1306LCDClock=100000` →
   Anzeige funktioniert weiter, reagiert aber träger; Log zeigt dann kein `400000 Hz`,
   sondern `100000 Hz`.
   `SD:/system.log` ist nach jedem Neustart neu (alter Inhalt gelöscht).
8. **Belastung**: 1 MB per FTP hoch-/runterladen **während** schnellem Drehen, Shortcuts,
   Klick/Long/Double → Ton bleibt stabil, `SD:/system.log` enthält **kein** `AUDIO STALL`.
9. **Gegenprobe strikt**: `hardware.ini` testweise in `minidexed.ini` umbenennen → Netz
   und Encoder bleiben aus (wie dokumentiert, kein Fallback).
10. **HD44780** (ab v0.5.5, z. B. DT-DX): `hardware_DT-DX.ini.sample` → `hardware.ini`,
    booten → das LCD zeigt die Bootmeldungen und danach die Eingabetest-Anzeige
    (16 × 2, zwei Zeilen, kein Scrollen). Log: `BOOT: HD44780 16x2 parallel (EN=17 …)`.
    Mit `LCDI2CAddress=0x27` und einem I²C-Backpack: `BOOT: HD44780 16x2 I2C address 0x27`.
    WLAN/FTP läuft parallel weiter (`NET: … FTP READY` im Log) – die LCD-Pins 22–25
    stören das WLAN nicht (WLAN = GPIO 34–39).

## Nächste Schritte (noch offen)

- Image v0.5.8 auf die SD-Karte schreiben, `hardware.ini` + `ftp.ini` anlegen und den
  Encoder-Test auf dem Pi 3 A+ durchführen (siehe „Eingabetest-Anzeige und Testanleitung")
- Danach: Synth_Dexed 2.0 integrieren (fester Pin `0dfa716f…`) – die Anwendung darf dann
  die generischen `TInputEvent`-Ereignisse für ihre Menüs auswerten
- Später: MIDI-Hardware-Schlüssel in `hardware.ini`, `global.ini` (falls gebraucht)
- GPL-3.0-Lizenztext (`LICENSE`) für Dexed816 ergänzen (Circle ist GPL-3.0)
