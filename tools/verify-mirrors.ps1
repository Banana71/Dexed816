<#
.SYNOPSIS
    Prueft die GitHub-Mirrors von Circle und Synth_Dexed gegen den Spiegelungsstand
    vom 2027-01-01.

.DESCRIPTION
    Nur lesende Operationen (git ls-remote). Keine Schreibzugriffe auf Repositories,
    keine Tokens, keine Aenderungen an den Originalen.

    Geprueft wird:
      1. Der Mirror enthaelt exakt die Referenzen des Snapshots (tools/mirror-snapshot-*.txt).
      2. Der festgeschriebene Commit ist im Mirror vorhanden.
      3. Informativ: ob das Original seit der Spiegelung weitergezogen ist.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\verify-mirrors.ps1
#>
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$env:GIT_TERMINAL_PROMPT = '0'

$targets = @(
    [pscustomobject]@{
        Name         = 'Circle'
        Original     = 'https://github.com/rsta2/circle.git'
        Mirror       = 'https://github.com/Banana71/Circle.git'
        Snapshot     = Join-Path $PSScriptRoot 'mirror-snapshot-Circle.txt'
        PinnedRef    = 'refs/heads/master'
        PinnedCommit = '20bc3101116de089a9a6deb6d5d909725cbf26be'
    },
    [pscustomobject]@{
        Name         = 'Synth_Dexed'
        Original     = 'https://codeberg.org/dcoredump/Synth_Dexed.git'
        Mirror       = 'https://github.com/Banana71/Synth_Dexed.git'
        Snapshot     = Join-Path $PSScriptRoot 'mirror-snapshot-Synth_Dexed.txt'
        PinnedRef    = 'refs/tags/2.0^{}'
        PinnedCommit = '0dfa716f14924c72357cd858bb33972f742bc827'
    }
)

function Get-Refs {
    param([string]$Url)
    $lines = & git ls-remote --heads --tags $Url 2>$null
    if ($LASTEXITCODE -ne 0) { throw "git ls-remote fehlgeschlagen: $Url" }
    return @($lines | ForEach-Object { ($_ -replace '\s+', ' ').Trim() } | Sort-Object)
}

function Normalize-Lines {
    param($Lines)
    return @($Lines | Where-Object { $_.Trim() } | ForEach-Object { ($_ -replace '\s+', ' ').Trim() } | Sort-Object)
}

$failed = 0
foreach ($t in $targets) {
    Write-Host "== $($t.Name) ==" -ForegroundColor Cyan

    $snapshot = Normalize-Lines (Get-Content -LiteralPath $t.Snapshot)
    $mirror   = Get-Refs $t.Mirror

    $diff = Compare-Object $mirror $snapshot
    if (@($diff).Count -eq 0) {
        Write-Host ("  [OK]   Mirror == Snapshot ({0} Refs)" -f $mirror.Count) -ForegroundColor Green
    }
    else {
        $failed++
        Write-Host ("  [FAIL] Mirror != Snapshot ({0} Refs im Mirror, {1} im Snapshot, {2} Abweichungen)" -f $mirror.Count, $snapshot.Count, @($diff).Count) -ForegroundColor Red
        $diff | ForEach-Object { Write-Host ("         {0} {1}" -f $_.SideIndicator, $_.InputObject) }
    }

    $pin = @($mirror | Where-Object { $_ -like "* $($t.PinnedRef)" })
    $pinSha = if ($pin.Count -gt 0) { ($pin[0] -split ' ')[0] } else { '<nicht gefunden>' }
    if ($pinSha -eq $t.PinnedCommit) {
        Write-Host ("  [OK]   {0} = {1}" -f $t.PinnedRef, $t.PinnedCommit) -ForegroundColor Green
    }
    else {
        $failed++
        Write-Host ("  [FAIL] {0}: erwartet {1}, gefunden {2}" -f $t.PinnedRef, $t.PinnedCommit, $pinSha) -ForegroundColor Red
    }

    $original = Get-Refs $t.Original
    $drift = Compare-Object $original $snapshot
    if (@($drift).Count -eq 0) {
        Write-Host "  [INFO] Original unveraendert gegenueber dem Spiegelungsstand" -ForegroundColor DarkGray
    }
    else {
        Write-Host ("  [INFO] Original ist weitergezogen ({0} abweichende Refs) - fuer Dexed816 ohne Bedeutung" -f @($drift).Count) -ForegroundColor Yellow
    }
}

Write-Host ''
if ($failed -eq 0) {
    Write-Host 'Ergebnis: alle Pruefungen bestanden.' -ForegroundColor Green
    exit 0
}
Write-Host ("Ergebnis: {0} Pruefung(en) fehlgeschlagen." -f $failed) -ForegroundColor Red
exit 1
