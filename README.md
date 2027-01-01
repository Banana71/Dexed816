# Dexed816

Quellenbasis und Dokumentation für **Dexed816** – eine 6-OP-FM-Synth-Anwendung
(Raspberry Pi, bare metal) auf Basis der beiden Open-Source-Projekte
[Circle](https://github.com/rsta2/circle) und
[Synth_Dexed](https://codeberg.org/dcoredump/Synth_Dexed).

Stand: **2027-01-01** – bisher nur Quellenbasis und Dokumentation, noch kein
Programmcode und keine Synthesizer-Funktionen.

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
src/                 Circle-Anwendung "Boot-Test" (main.cpp, kernel.cpp/h, version.h, Makefile)
config/              circle-config.mk -> wird als third_party/Circle/Config.mk kopiert
third_party/Circle/      Submodul, Pin 20bc3101… (Circle 51.1.1)
third_party/Synth_Dexed/ Submodul, Pin 0dfa716f… (Release 2.0), noch nicht gebaut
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
Dexed816 0.2.1  /  SSD1306 READY    (Endzustand, danach 1-Hz-Heartbeat der Act-LED)
```

Zum Font: `CTerminalDevice` nutzt standardmäßig `Font8x16` – dessen Zeichenzelle ist
wegen `extra_height = 3` **19 px** hoch, in 32 px Höhe passt also nur **eine** Zeile
(jedes `\n` scrollt die erste Zeile weg). Deshalb ist `Font8x12` (Zelle 8 × 15 px)
fest eingestellt: 2 Zeilen à 15 px, 16 Spalten.

Schlägt ein Schritt fehl, ist noch kein Ausgabemedium verfügbar; der Fehler wird
über die **Act-LED** signalisiert (n Blinks, dann 1,5 s Pause, endlos):

| Blinks | Fehlgeschlagener Schritt |
|---|---|
| 1 | `CI2CMaster::Initialize()` (I²C-Controller) |
| 2 | kein ACK auf 0x3C (Display nicht gefunden / Verdrahtung) |
| 3 | `CSSD1306Display::Initialize()` (SSD1306-Kommando abgelehnt) |
| 4 | `CTerminalDevice::Initialize()` (Speicher/Terminal) |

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

## Hinweis für Windows-Arbeitsplätze

Global ist `core.autocrlf=true` gesetzt; das macht die Makefiles der Submodule zu
CRLF und bricht den Build. Deshalb:

```powershell
git config core.autocrlf false
git submodule foreach --recursive "git config core.autocrlf false"
```

## Nächste Schritte (noch offen)

- Neues Image (v0.2.1) in GitHub Actions bauen, auf SD-Karte schreiben, SSD1306-Anzeige auf dem Pi 3 Model A+ prüfen
- Danach: I²S-/PCM5102-Audioausgabe, erst anschließend Synth_Dexed-Integration
- GPL-3.0-Lizenztext (`LICENSE`) für Dexed816 ergänzen (Circle ist GPL-3.0)
