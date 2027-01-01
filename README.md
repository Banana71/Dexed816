# Dexed816

Quellenbasis und Dokumentation für **Dexed816** – eine 6-OP-FM-Synth-Anwendung
(Raspberry Pi, bare metal) auf Basis der beiden Open-Source-Projekte
[Circle](https://github.com/rsta2/circle) und
[Synth_Dexed](https://codeberg.org/dcoredump/Synth_Dexed).

Stand: **2027-01-01** – v0.3.0: Circle-Bare-Metal-Start, SSD1306-Statusanzeige über
I²C und 440-Hz-Testton über I²S/PCM5102. Synth_Dexed ist eingebunden, wird aber noch
nicht initialisiert.

## Feste externe Stände

| Bibliothek | Original | Eigener GitHub-Mirror | Fester Stand | Lizenz |
|---|---|---|---|---|
| Circle | https://github.com/rsta2/circle | https://github.com/Banana71/Circle | `master` = `20bc3101116de089a9a6deb6d5d909725cbf26be` | GPL-3.0 |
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
src/oscillator.*     Sinus-Oszillator, unverändert aus Circle sample/34-sounddevices
src/synthmodule.h    Basisklasse des Oszillators, unverändert aus Circle sample/34-sounddevices
config/              circle-config.mk -> wird als third_party/Circle/Config.mk kopiert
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
# 1) Submodule holen (NICHT rekursiv: addon/wlan/hostap und addon/lvgl/lvgl werden nicht gebraucht)
git submodule update --init third_party/Circle third_party/Synth_Dexed

# 2) Circle konfigurieren und bauen
cp config/circle-config.mk third_party/Circle/Config.mk
(cd third_party/Circle && ./makeall -j"$(nproc)")

# 3) Display-Addon bauen (SSD1306-Treiber, nicht Teil von makeall)  ->  addon/display/libdisplay.a
make -C third_party/Circle/addon/display -j"$(nproc)"

# 4) Dexed816-Kernel bauen  ->  src/kernel8.img
make -C src

# 5) Raspberry-Pi-Firmware holen (Revision ist in third_party/Circle/boot/Makefile gepinnt)
make -C third_party/Circle/boot firmware
```

Referenz-Build ist der GitHub-Actions-Workflow `.github/workflows/build-pi3.yml`
(er prüft zusätzlich, dass die Submodul-Pins exakt den dokumentierten Commits entsprechen).

### SD-Karte (FAT32, erste Partition)

| Datei | Herkunft |
|---|---|
| `kernel8.img` | Build (`src/kernel8.img`) |
| `bootcode.bin`, `start.elf`, `fixup.dat` | `third_party/Circle/boot/` (Firmware) |
| `LICENCE.broadcom`, `COPYING.linux` | `third_party/Circle/boot/` (Lizenzen, mitkopieren) |
| `config.txt` | Kopie von `third_party/Circle/boot/config64.txt` (setzt `arm_64bit=1`, `kernel=kernel8.img` für `[pi3]`/`[pi3+]`) |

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

## Hinweis für Windows-Arbeitsplätze

Global ist `core.autocrlf=true` gesetzt; das macht die Makefiles der Submodule zu
CRLF und bricht den Build. Deshalb:

```powershell
git config core.autocrlf false
git submodule foreach --recursive "git config core.autocrlf false"
```

## Nächste Schritte (noch offen)

- Neues Image (v0.3.1) in GitHub Actions bauen, auf SD-Karte schreiben, 440-Hz-Ton am PCM5102 hören
- Erst danach: Synth_Dexed 2.0 integrieren (fester Pin `0dfa716f…`)
- GPL-3.0-Lizenztext (`LICENSE`) für Dexed816 ergänzen (Circle ist GPL-3.0)
