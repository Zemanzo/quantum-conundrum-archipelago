# Installs or removes the Quantum Conundrum Archipelago mod. Started by install.bat and uninstall.bat.
param([string]$Game, [switch]$Uninstall, [switch]$Quiet, [switch]$RemoveSaves)
$ErrorActionPreference = 'Stop'
function Stop-With([string]$text) { Write-Host $text -ForegroundColor Red; exit 1 }
function Get-Hash256([string]$file) { (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash }
function Find-Game {
    $steam = @()
    foreach ($k in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam') {
        $p = Get-ItemProperty $k -ErrorAction SilentlyContinue
        if ($p.SteamPath) { $steam += $p.SteamPath }; if ($p.InstallPath) { $steam += $p.InstallPath }
    }
    foreach ($s in $steam) {
        $dirs = @($s); $vdf = Join-Path $s 'steamapps\libraryfolders.vdf'
        if (Test-Path -LiteralPath $vdf) { $dirs += [regex]::Matches((Get-Content -LiteralPath $vdf -Raw), '"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value -replace '\\\\', '\' } }
        foreach ($d in $dirs) { $g = Join-Path $d 'steamapps\common\Quantum Conundrum'; if (Test-Path -LiteralPath "$g\Binaries\Win32\TryGame-Win32-Shipping.exe") { return $g } }
    }
}
if (!$Game) { $Game = Find-Game; if (!$Game) { Stop-With 'Quantum Conundrum was not found. Drag its folder onto the .bat file instead.' } }
$Game = $Game.TrimEnd('\', '"'); $bin = "$Game\Binaries\Win32"; $exe = "$bin\TryGame-Win32-Shipping.exe"
if (!(Test-Path -LiteralPath $exe)) { Stop-With "This is not a Quantum Conundrum folder: $Game" }
$running = Get-Process 'TryGame-Win32-Shipping' -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq (Resolve-Path -LiteralPath $exe).Path }
if ($running) { Stop-With 'The game is running. Close it first.' }
$dll = "$bin\dinput8.dll"; $note = "$bin\qc_archipelago.json"; $user = "$Game\playuser"
if (!$Quiet) { Write-Host "Game folder: $Game"; Write-Host $(if ($Uninstall) { 'This removes the Archipelago mod.' } else { 'This installs the Archipelago mod. Your own save and settings are not changed.' }); if ((Read-Host 'Continue? (y/n)') -ne 'y') { exit 0 } }
if ($Uninstall) {
    if (!(Test-Path -LiteralPath $note)) { Stop-With 'The mod is not installed here (qc_archipelago.json is missing). Nothing was changed.' }
    $info = Get-Content -LiteralPath $note -Raw | ConvertFrom-Json
    if (Test-Path -LiteralPath $dll) {
        if ((Get-Hash256 $dll) -ne $info.sha256) { Stop-With 'dinput8.dll is not the file this installer put there. Nothing was changed.' }
        Remove-Item -LiteralPath $dll
    }
    foreach ($f in $note, "$bin\qcap.log") { if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f } }
    if ($RemoveSaves -and (Test-Path -LiteralPath "$user\made_by_qc_archipelago.txt")) { Remove-Item -LiteralPath $user -Recurse }
    Write-Host 'The mod is removed. The game is back to normal.' -ForegroundColor Green
    if (Test-Path -LiteralPath $user) { Write-Host "Your Archipelago saves are still in $user. Delete that folder if you don't need them." }
    exit 0
}
$new = "$PSScriptRoot\dinput8.dll"
if (!(Test-Path -LiteralPath $new)) { Stop-With 'dinput8.dll is missing. Unpack the whole zip first.' }
if (Test-Path -LiteralPath $dll) {
    $known = if (Test-Path -LiteralPath $note) { (Get-Content -LiteralPath $note -Raw | ConvertFrom-Json).sha256 }
    if ((Get-Hash256 $dll) -ne $known) { Stop-With 'There is already another dinput8.dll in the game folder, from another mod. Nothing was changed.' }
}
Copy-Item -LiteralPath $new -Destination $dll -Force
@{ sha256 = (Get-Hash256 $dll); installed = (Get-Date -Format s) } | ConvertTo-Json | Set-Content -LiteralPath $note -Encoding UTF8
if (!(Test-Path -LiteralPath $user)) {
    [void](New-Item -ItemType Directory $user); Set-Content -LiteralPath "$user\made_by_qc_archipelago.txt" 'Saves and settings for playing with Archipelago. Safe to delete when you no longer need them.'
    # start with the player's own settings, such as key binds; the originals are only read
    $mine = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'My Games\UnrealEngine3\TryGame\Config'
    if (Test-Path -LiteralPath $mine) { $to = "$user\My Games\UnrealEngine3\TryGame"; [void](New-Item -ItemType Directory $to -Force); Copy-Item -LiteralPath $mine -Destination $to -Recurse }
}
Write-Host 'The mod is installed. Start the game from Steam as usual, and connect with the Quantum Conundrum Client in the Archipelago Launcher.' -ForegroundColor Green
