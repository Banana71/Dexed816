# Verifikationsprotokoll: Spiegelung Circle / Synth_Dexed

Datum: 2027-01-01 (MEZ, UTC+1) · Konto: `Banana71` · Werkzeug: `git 2.54.0.windows.1`

## 1. Ausgangslage und Sicherheitsprüfungen

| Prüfung | Ergebnis |
|---|---|
| Ziel-Repos `Banana71/Circle`, `Banana71/Synth_Dexed` vor der Anlage | **nicht vorhanden** (HTTP 404, auch authentifiziert geprüft) |
| `git ls-remote` auf die neu angelegten Ziel-Repos vor dem Push | **0 Refs** (leer) → `push --mirror` konnte nichts überschreiben |
| Zugriff auf die Originale | anonym lesbar (kein Login nötig) |
| GitHub-Anmeldung | Git Credential Manager, OAuth-Token, Scopes `gist, repo, workflow` |
| Änderungen an den Originalen | keine (ausschließlich `ls-remote` / `clone --mirror`, keine Pushes) |

## 2. Durchführung

```powershell
# 1) Vollständige Bare-Mirrors der Originale
git clone --mirror https://github.com/rsta2/circle.git            C:\Users\banan\GitMirrors\Circle.git
git clone --mirror https://codeberg.org/dcoredump/Synth_Dexed.git C:\Users\banan\GitMirrors\Synth_Dexed.git

# 2) PR-Refs entfernen (siehe Abschnitt 5, known limitation)
#    refs/pull/* gehoert nicht zur klonbaren Historie und ist auf GitHub schreibgeschuetzt
git -C <mirror>.git for-each-ref --format='%(refname)' refs/pull | foreach { git -C <mirror>.git update-ref -d $_ }

# 3) Leere Ziel-Repos anlegen (GitHub API, ohne auto_init) und spiegeln
git -C C:\Users\banan\GitMirrors\Circle.git       push --mirror https://github.com/Banana71/Circle.git
git -C C:\Users\banan\GitMirrors\Synth_Dexed.git  push --mirror https://github.com/Banana71/Synth_Dexed.git
```

Push-Protokoll (gekürzt): Circle `* [new branch] develop, master` + 83 × `* [new tag]`;
Synth_Dexed `* [new branch] dev, master` + `* [new tag] 1.0, 2.0`; beide Exit-Code **0**.

## 3. Verifikation (nach dem Push)

Geprüft wurde gegen **frische Klone der GitHub-Mirrors** (also genau das, was Nutzer später sehen),
nicht gegen den lokalen Cache.

| Prüfung | Circle | Synth_Dexed |
|---|---|---|
| Refs (heads+tags) lokaler Mirror vs. Original | 85 / 85, **diff = 0** | 4 / 4, **diff = 0** |
| Refs (heads+tags) GitHub-Mirror vs. Original | 85 / 85, **diff = 0** | 4 / 4, **diff = 0** |
| Commit-Anzahl `rev-list --all --count` | 2431 = 2431 | 217 = 217 |
| `git fsck --full` im Mirror | ohne Befund | ohne Befund |
| Tag `2.0` vorhanden | – | **ja**, `2.0^{commit}` = `0dfa716f14924c72357cd858bb33972f742bc827` |
| Erreichbarkeit über GitHub-URL | HTTP 200 | HTTP 200 |
| Default-Branch auf GitHub | `master` (nach Korrektur) | `master` (nach Korrektur) |

Zusätzlich korrigiert: GitHub hatte als Default-Branch zunächst `develop` bzw. `dev`
(alphabetisch zuerst) gesetzt; per API auf `master` umgestellt – identisch zum jeweiligen Original.

Ergebnis: **Alle Prüfungen bestanden.** Die Commit-Hashes von Branches und Tags der Spiegel
stimmen exakt mit den Originalen überein; die komplette, von Branches/Tags erreichbare
Historie ist vorhanden.

## 4. Nachprüfbarkeit

Die Soll-Ref-Listen der Originale zum Spiegelungszeitpunkt liegen als Snapshot bei:

- `tools/mirror-snapshot-Circle.txt` (168 Zeilen = 85 Refs + 83 Peeled-Zeilen der annotierten Tags)
- `tools/mirror-snapshot-Synth_Dexed.txt` (6 Zeilen = 4 Refs + 2 Peeled-Zeilen)

Prüfskript (nur lesend, keine Tokens, keine Schreibzugriffe):

```powershell
powershell -ExecutionPolicy Bypass -File tools\verify-mirrors.ps1
```

Das Skript vergleicht die GitHub-Mirrors mit den Snapshots, prüft die festgeschriebenen
Commits (Circle `20bc3101…`, Synth_Dexed `0dfa716f…`) und meldet informativ, ob die
Originale inzwischen weitergezogen sind (erwartet, aber ohne Bedeutung für Dexed816).

## 5. Bekannte Einschränkungen

- **`refs/pull/*` werden nicht gespiegelt.** GitHub stellt diesen Namespace für Pull-Requests
  bereit; er ist schreibgeschützt und wird von normalen Klons nicht übertragen.
  Betroffen: Circle 196 PR-Refs (349 Commits, die nur dort erreichbar sind), Synth_Dexed
  17 PR-Refs (45 Commits). Alle Commits, die von Branches oder Tags erreichbar sind,
  sind vollständig gespiegelt.
- **Circle-Submodule:** `addon/wlan/hostap` und `addon/lvgl/lvgl` sind nur als Gitlinks
  (Commit-Referenzen) im Mirror enthalten. Ihr Inhalt kommt beim
  `git submodule update --init --recursive` aus den jeweiligen Upstream-Repositories.
  Falls eine vollständig offline-fähige Quelle nötig wird, müssten diese beiden
  Repositories zusätzlich gespiegelt werden (nicht Teil dieses Auftrags).
- **Kein Git-LFS:** In beiden Projekten wird kein Git LFS verwendet; es fehlen keine
  Large-File-Objekte.
