# Externe Quellen: Circle und Synth_Dexed (eigene GitHub-Mirrors)

Stand: 2027-01-01

Dieses Dokument beschreibt die Quellenbasis, auf der Dexed816 aufsetzt: zwei
vollständige Git-Mirrors der Original-Projekte unter dem GitHub-Konto **Banana71**.

## 1. Grundsätze

- **Keine Änderungen an den Original-Repositories.** Die Originale werden ausschließlich
  lesend verwendet (Spiegelung, keine Pushes, keine Issues/PRs).
- **Keine automatische Aktualisierung.** Beide Mirrors sind festgeschriebene
  Schnappschüsse (Snapshots). Ein Update erfolgt erst nach ausdrücklicher Entscheidung
  und erfolgreichem Funktionstest (siehe Abschnitt 7).
- **Vollständigkeit.** Alle Branches, alle Tags und die gesamte, von Branches und Tags
  erreichbare Commit-Historie wurden übertragen. Die Commit-Hashes sind identisch mit
  denen der Originale (nachprüfbar mit `tools/verify-mirrors.ps1`).
- **Lizenz- und Urheberrechtshinweise bleiben erhalten.** Die Lizenzdateien, `CREDITS`,
  `CHANGELOG.md` und sämtliche Copyright-Vermerke in den Quelldateien sind Bestandteil
  der gespiegelten Commits und damit 1:1 vorhanden. An den Spiegel-Repositorys wurden
  keine Commits hinzugefügt oder verändert (kein README-Patch, kein Umbenennen).

## 2. Übersicht

| Projekt | Original-Repository | Eigener GitHub-Mirror | Fester Stand | Lizenz |
|---|---|---|---|---|
| Circle | https://github.com/rsta2/circle | https://github.com/Banana71/Circle | `master` = `20bc3101116de089a9a6deb6d5d909725cbf26be` | GPL-3.0 |
| Synth_Dexed | https://codeberg.org/dcoredump/Synth_Dexed | https://github.com/Banana71/Synth_Dexed | Release **2.0** = `0dfa716f14924c72357cd858bb33972f742bc827` | GPL-3.0 + Apache-2.0 (msfa) |

**Spiegelungszeitpunkt: 2027-01-01, 17:19–17:22 Uhr MEZ (16:19–16:22 UTC)**

| Schritt | Zeit (UTC) |
|---|---|
| `git clone --mirror` Circle | 16:19:01 – 16:19:26 |
| `git clone --mirror` Synth_Dexed | 16:19:01 – 16:19:44 |
| `git push --mirror` Circle | 16:21:02 – 16:21:57 |
| `git push --mirror` Synth_Dexed | 16:21:02 – 16:22:07 |

**Eigenschaften der Mirror-Repositories auf GitHub**

| Eigenschaft | Wert |
|---|---|
| Sichtbarkeit | public (lesbar für alle; Schreibzugriff nur über das Konto `Banana71`) |
| Default-Branch | `master` (wie im jeweiligen Original) |
| Issues / Wiki / Projects | deaktiviert (reine Quell-Mirrors) |
| Beschreibung | enthält Original-URL und Hinweis „not auto-updated" |
| Zusätzliche Commits | keine |
| Lokale Bare-Mirrors (Cache) | `C:\Users\banan\GitMirrors\Circle.git`, `C:\Users\banan\GitMirrors\Synth_Dexed.git` |

## 3. Circle

| Feld | Wert |
|---|---|
| Original | https://github.com/rsta2/circle |
| Mirror | https://github.com/Banana71/Circle |
| Default-Branch | `master` |
| Branch `master` | `20bc3101116de089a9a6deb6d5d909725cbf26be` (2026-11-21, „.github: Update pull_request_template.md") |
| Branch `develop` | `814d591fac6ff2886c8426313014f6aa426523b4` (2026-12-28, „Update README.md and CHANGELOG.md for Circle 52") |
| Tags | 83 annotierte Tags: `Step1` … `Step51.1.1` (Entwicklungsschritte, keine klassischen Releases); zuletzt `Step51`, `Step51.1`, `Step51.1.1` |
| Commits (über Branches/Tags erreichbar) | 2431 |
| Lizenz | GNU General Public License v3 – `LICENSE` im Wurzelverzeichnis |
| Weitere Hinweise | `CREDITS`, `CHANGELOG.md`, `CONTRIBUTING.md` |
| Submodule (nur Gitlinks, Inhalt nicht Teil des Mirrors) | `addon/wlan/hostap` → https://github.com/rsta2/hostap.git, `addon/lvgl/lvgl` → https://github.com/lvgl/lvgl.git |

**Festgeschriebener Stand für Dexed816:** `master` = `20bc3101116de089a9a6deb6d5d909725cbf26be`.
(`develop` ist neuer, gilt aber nicht als Release-Stand und wird nicht verwendet.)

## 4. Synth_Dexed

| Feld | Wert |
|---|---|
| Original | https://codeberg.org/dcoredump/Synth_Dexed |
| Mirror | https://github.com/Banana71/Synth_Dexed |
| Verbindlicher Zielstand | **Release 2.0** – https://codeberg.org/dcoredump/Synth_Dexed/releases/tag/2.0 |
| Tag `2.0` (annotiert) | Tag-Objekt `df7b5ff5bab14c93c4b4550d69119e2872c5c0c7` → Commit `0dfa716f14924c72357cd858bb33972f742bc827` |
| **Festgeschriebener Commit** | **`0dfa716f14924c72357cd858bb33972f742bc827`** – 2026-12-30 17:04:50 +01:00, „Small changes." |
| Release-Zeitpunkt | 2026-12-30 17:09:47 +01:00 (keine Binär-Assets, nur Quellen) |
| Branch `master` | `e65e61d3c89b48dedfc5d8ce1e24777fb20995f1` (2026-12-31) – **5 Commits nach 2.0**, nicht verwenden |
| Branch `dev` | `f402471f1d141060fd6b8564edf72ee01714bf38` (2026-12-31) – Entwicklungsstand, nicht verwenden |
| Tags | `1.0` → `e3f524c8bd92cdd37d0aea2728ea991254dda8ab`, `2.0` → `0dfa716f14924c72357cd858bb33972f742bc827` |
| Commits (über Branches/Tags erreichbar) | 217 |
| Lizenz | **GPL-3.0** (`LICENSE-GPL3.txt`) für Synth_Dexed/MicroDexed; **Apache-2.0** (`LICENSE-APACHE2.txt`) für die msfa-Komponente |
| Herkunft / Urheber (README) | Port der Dexed-Sound-Engine von Pascal Gauthier (asb2m10/dexed), das auf music-synthesizer-for-android (Raph Levien / msfa-Team, Google) basiert; Maintainer: Holger Wirtz (dcoredump) |

**Wichtig:** `master` und `dev` des Mirrors sind **neuer** als Release 2.0. Für Dexed816 ist
ausschließlich der Commit `0dfa716f14924c72357cd858bb33972f742bc827` zulässig. Der Stand muss
immer über den Commit-Hash (bzw. das Submodul-Pin) festgelegt werden – **nie** über einen
Branch-Namen und **nie** über `git submodule update --remote`.

## 5. Lizenz- und Urheberrechtshinweise

Die Spiegelung verändert keine Datei und keine Commit-Metadaten; alle Hinweise sind
dadurch unverändert in den Mirrors enthalten:

| Projekt | Dateien im Repo | Inhalt |
|---|---|---|
| Circle | `LICENSE` | GNU GPL v3 (Volltext) |
| Circle | `CREDITS`, `CHANGELOG.md`, `CONTRIBUTING.md` | Urheber- und Projektangaben |
| Synth_Dexed | `LICENSE-GPL3.txt`, `LICENSE-APACHE2.txt` | GPL-3.0 (Projekt) und Apache-2.0 (msfa-Anteile) |
| Synth_Dexed | `README.md` (Abschnitte „License", „Credits & thanks") | Zuordnung der Herkunft und Danksagungen |

Pflichten bei der Nutzung in Dexed816 (Kurzform, keine Rechtsberatung):

- **GPL-3.0:** Weitergabe des abgeleiteten Werks nur unter GPL-3.0, Quellenoffenlegung,
  Lizenztext beilegen, Änderungen kennzeichnen.
- **Apache-2.0 (msfa):** Lizenztext und Urheberrechtshinweise beibehalten, Änderungen
  an den Apache-2.0-Dateien kenntlich machen.
- Die ursprünglichen Copyright-Vermerke in den Quelldateien dürfen nicht entfernt werden.

## 6. Einbindung als Git-Submodul (für später, noch nicht ausgeführt)

Empfohlene Ablage innerhalb des Dexed816-Repositories: `third_party/Synth_Dexed` und
`third_party/circle`. Der Commit wird explizit gepinnt:

```powershell
# im Dexed816-Repository (nach git init)

# Synth_Dexed auf Release 2.0 festnageln
git submodule add https://github.com/Banana71/Synth_Dexed.git third_party/Synth_Dexed
git -C third_party/Synth_Dexed checkout 0dfa716f14924c72357cd858bb33972f742bc827
git add .gitmodules third_party/Synth_Dexed
git commit -m "Pin Synth_Dexed to release 2.0 (0dfa716f)"

# Circle auf den festgeschriebenen master-Commit festnageln
git submodule add https://github.com/Banana71/Circle.git third_party/circle
git -C third_party/circle checkout 20bc3101116de089a9a6deb6d5d909725cbf26be
git add .gitmodules third_party/circle
git commit -m "Pin Circle to master 20bc3101"
```

Hinweise:

- `git submodule add` lädt den Default-Branch (`master`); der `checkout` auf den
  gewünschten Commit ist der eigentliche Pin. Das Submodul wird im Index auf genau
  diesen Commit festgeschrieben.
- Kontrolle: `git submodule status` – ein `+` vor dem Hash bedeutet „ausgecheckter Commit
  weicht vom gepinnten Commit ab".
- **Nicht verwenden:** `git submodule update --remote` (würde auf den neuesten
  `master`/`dev`-Stand springen und den Pin zerstören).
- Frischer Klon inkl. Untermodulen: `git clone --recurse-submodules <Dexed816-URL>`.
  Bei Circle werden dabei zusätzlich die beiden Unter-Submodule (`addon/wlan/hostap`,
  `addon/lvgl/lvgl`) aus ihren eigenen Upstream-Repositories geladen.
- Die Lizenztexte der Submodule liegen in den Submodul-Verzeichnissen und sind damit
  Teil des Dexed816-Quellbaums.

## 7. Update-Regeln

Beide Mirrors sind **eingefroren**. Es gibt keine Automatik (kein Cron, keine CI, kein
Scheduled Sync).

Ein Update erfolgt ausschließlich:

1. auf ausdrückliche Entscheidung (z. B. „Circle auf Step52 aktualisieren"),
2. mit Blick auf Release Notes/CHANGELOG des Originals,
3. mit anschließendem Funktionstest von Dexed816 auf der Zielhardware,
4. mit Anpassung des Pins in Dexed816 und Aktualisierung dieser Dokumentation.

Technischer Ablauf eines späteren Updates (nur nach Freigabe):

```powershell
# 1) Neue Commits/Tags vom Original holen (gegenueber dem Original nur lesend)
git -C C:\Users\banan\GitMirrors\Circle.git remote update --prune

# 2) refs/pull/* erneut entfernen (falls der Fetch sie wieder mitbringt)
git -C C:\Users\banan\GitMirrors\Circle.git for-each-ref --format='%(refname)' refs/pull |
    ForEach-Object { git -C C:\Users\banan\GitMirrors\Circle.git update-ref -d $_ }

# 3) Spiegel aktualisieren
git -C C:\Users\banan\GitMirrors\Circle.git push --mirror https://github.com/Banana71/Circle.git

# 4) Snapshot, Doku und Pruefskript aktualisieren
```

**Achtung:** `git push --mirror` löscht Refs im Ziel, die lokal nicht existieren. Der
Befehl darf deshalb nur gegen die reinen Mirror-Repositories laufen – niemals gegen ein
Repository, in dem eigene Commits liegen.

## 8. Verifikation und Nachprüfbarkeit

| Prüfung | Ergebnis |
|---|---|
| Refs (Branches+Tags) GitHub-Mirror vs. Original | Circle 85/85, Synth_Dexed 4/4 – **diff = 0** |
| Commit-Anzahl | Circle 2431 = 2431, Synth_Dexed 217 = 217 |
| Tag `2.0` im Mirror | vorhanden, Commit `0dfa716f14924c72357cd858bb33972f742bc827` |
| `git fsck --full` | ohne Befund |
| GitHub-URLs | HTTP 200 |

Details: [VERIFICATION_2027-01-01.md](VERIFICATION_2027-01-01.md).
Wiederholbar mit `tools/verify-mirrors.ps1` gegen die Snapshots
`tools/mirror-snapshot-Circle.txt` und `tools/mirror-snapshot-Synth_Dexed.txt`.

## 9. Offene Punkte

- Dexed816 ist noch kein Git-Repository (`git init` steht aus).
- Die beiden Circle-Submodule (`rsta2/hostap`, `lvgl/lvgl`) sind **nicht** gespiegelt;
  bei Bedarf (Offline-Reproduzierbarkeit) könnten sie später als eigene Mirrors ergänzt werden.
- `refs/pull/*` der Originale ist nicht Teil der Spiegel (siehe Verifikationsprotokoll,
  Abschnitt 5).
- Der Circle-Branch `develop` ist neuer als `master` (Circle 52 in Arbeit); als Release-Stand
  gilt weiterhin `master`.


