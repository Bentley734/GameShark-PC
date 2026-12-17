# Extract the whole release first. Run .\Install.ps1 -WhatIf to preview.
# For a portable installation use .\Install.ps1 -VodkaDir 'D:\VODKA'.
[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateNotNullOrEmpty()]
    [string]$VodkaDir = (Join-Path $env:LOCALAPPDATA 'VODKA')
)

$ErrorActionPreference = 'Stop'
# Keep the script ASCII for Windows PowerShell 5.1.
$displayName = 'GameShark'
# Shared renderer builds from previous emulator, music and video releases.
# A different local build could be newer or customized. Leave it untouched.
$previousRenderers = @(
    '7C23485475E8C70D4EBE727BA48FC259C10638DE776A3ADD90A61E0425BAB376' # Digamma 0.5.1
    '69DC9A9A0E18F435F376179AB703539023C3C363A1B929EC3407F4453EC90E85' # Digamma 0.5.2
    '4B90796CB3AFC701213F0E970C5452F4DDF9D0317978EF938489AC0746065D34' # Digamma 0.5.3
    'D462EB5F202576023D16554C87191F7ED6CC879C27BB29A8D6ED87E0C6DEC206' # Spotify 0.1.0
    '8241BE8308426DCD4E9F5FD6971E23B3BF2AEF6A0FBA8549E0B8ABD04B8A2FF3' # Theme update
    '2FF1B9B919A858A04EAF9794D8B5C2BAD079367D19C9C2DE772996894F6046FE' # Plex Video
    '949A826DE8617FB2A6CD49C5239FBC9BD882511A442BD8C06C1FE30550F293C3' # Plex 0.1.1
    '1DE10854B435C068F155E8331CC889FFA641CF524F29D2E153AF752A94F43EBB' # Digamma 0.5.4, Spotify 0.1.1, Plex 0.1.2
    '1395C2EC1B0BC668BAE4DE251D7270E8DDE19C1F2AD7AFA4FD263B3424FBCE24' # Sixify 0.1.2 / Netsix 0.1.3
    '48BEF789136D26E2EA6ADD494A4087B13887532FF727B0A145BF384D5964315A' # Shared host without splash screens
    'F2E3E6EAC4FB7BF1E8CB272F134A6DB72C5FC9BDBD9953A33874E8501EDDBFCF' # GameShark preview
)

function Get-GameSharkDigest([string]$Path) {
    $hash = [Security.Cryptography.SHA256]::Create()
    try {
        $stream = [IO.File]::OpenRead($Path)
        try { [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-', '') }
        finally { $stream.Dispose() }
    } finally { $hash.Dispose() }
}

function Test-GameSharkPath([string]$Path, [bool]$Directory) {
    if (!(Test-Path -LiteralPath $Path)) { return $false }
    $item = Get-Item -LiteralPath $Path -Force
    if ($item.PSProvider.Name -ne 'FileSystem' -or $item.PSIsContainer -ne $Directory -or
        ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Unexpected file type or link at $Path. Check the folder before installing."
    }
    return $true
}

if (!(Test-GameSharkPath $VodkaDir $true) -or
    !(Test-GameSharkPath (Join-Path $VodkaDir 'vodka.exe') $false)) {
    throw "Could not find vodka.exe in $VodkaDir. Use -VodkaDir with the folder containing vodka.exe."
}
$root = (Get-Item -LiteralPath $VodkaDir).FullName
if ($root -eq $PSScriptRoot -or $PSScriptRoot.StartsWith(
        $root.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Extract the ZIP to a separate folder outside VODKA and run Install.ps1 there.'
}
if (Get-Process -Name 'vodka','larp','game_scarlett_master','GTAVI','GTA6' -ErrorAction SilentlyContinue) {
    throw "Close VODKA and the game before installing $displayName."
}

$folders = @('mods', 'mods\GameShark', 'menyooStuff', 'menyooStuff\plugins')
$missing = @()
foreach ($folder in $folders) {
    if (!(Test-GameSharkPath (Join-Path $PSScriptRoot $folder) $true)) {
        throw "Missing $folder in the release. Extract the entire ZIP before installing."
    }
    $destination = Join-Path $root $folder
    if (!(Test-GameSharkPath $destination $true)) { $missing += $destination }
}

# Update only the two GameShark modules and the known shared host.
$package = @('mods\GameShark\Player.dll','menyooStuff\plugins\ifruit_gameshark.dll','mods\Digamma.dll')
foreach ($hostName in @('Spotify.dll','Plexify.dll','Digamma.asi')) {
    if (Test-Path -LiteralPath (Join-Path $root "mods\$hostName")) {
        throw "Another phone host ($hostName) is installed. Move it outside mods before installing $displayName."
    }
}
$backup = Join-Path $root ('GameShark-backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
if (Test-Path -LiteralPath $backup) { throw "Backup already exists at $backup. Try again." }
$changes = @()
foreach ($name in $package) {
    $target = Join-Path $root $name
    $exists = Test-GameSharkPath $target $false
    $source = Join-Path $PSScriptRoot $name
    if (!(Test-GameSharkPath $source $false)) { throw "Missing $name. Extract the entire ZIP again." }
    if ($exists) {
        $before = Get-GameSharkDigest $target
        if ($before -eq (Get-GameSharkDigest $source)) { continue }
        if ($name -eq 'mods\Digamma.dll' -and $before -notin $previousRenderers) {
            throw "Unrecognized shared renderer at $target. No files changed. Check for a newer release or move this DLL outside mods before retrying."
        }
    }
    $changes += [pscustomobject]@{
        Name = $name; Source = $source; Target = $target; Exists = $exists
        Original = Join-Path $backup $name
        Stage = Join-Path $backup ('new-' + [IO.Path]::GetFileName($name))
        Saved = $false; Installed = $false
    }
}

if ($changes.Count) {
    $previous = @($changes | Where-Object Exists)
    $incoming = @($changes | Where-Object Source)
    if ($previous.Count) { Write-Output "Back up $($previous.Name -join ', ') to $backup." }
    if ($incoming.Count) { Write-Output "Install $($incoming.Name -join ', ')." }
    if (!$PSCmdlet.ShouldProcess($root, "Install $displayName with a shared phone renderer")) { return }
    $created = @()
    $staged = $false
    try {
        # Stage on the same volume so each move is atomic and refuses to overwrite.
        [void](New-Item -ItemType Directory -Path $backup)
        $staged = $true
        foreach ($file in $incoming) { [IO.File]::Copy($file.Source, $file.Stage, $false) }
        foreach ($folder in $missing) {
            [void][IO.Directory]::CreateDirectory($folder)
            $created = @($folder) + $created
        }
        foreach ($file in $previous) {
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file.Original))
            [IO.File]::Move($file.Target, $file.Original)
            $file.Saved = $true
        }
        foreach ($file in $incoming) {
            [IO.File]::Move($file.Stage, $file.Target)
            $file.Installed = $true
        }
        if ($previous.Count) {
            $restore = @(
                'Close VODKA and the game.'
                foreach ($file in $incoming) { "Move $($file.Target) outside VODKA." }
                "Copy the backed-up files to $root, keeping the same relative paths."
                'Leave other apps, settings, saves and Menyoo files in place.'
            )
            Set-Content -LiteralPath (Join-Path $backup 'Restore.txt') -Value $restore -Encoding UTF8
        }
    } catch {
        $cause = $_.Exception.Message
        $incomplete = $false
        foreach ($file in $changes) {
            try {
                if ($file.Installed) { [IO.File]::Move($file.Target, $file.Stage) }
                if ($file.Saved) { [IO.File]::Move($file.Original, $file.Target) }
            } catch {
                $incomplete = $true
                Write-Warning "Could not restore $($file.Target). $($_.Exception.Message)"
            }
        }
        if ($incomplete) {
            throw "Install failed. $cause Close the game and restore the remaining originals from $backup."
        }
        foreach ($folder in $created) {
            try { [IO.Directory]::Delete($folder) } catch { Write-Warning "Kept folder $folder." }
        }
        if ($staged) {
            try {
                foreach ($file in $incoming) { [IO.File]::Delete($file.Stage) }
                [IO.File]::Delete((Join-Path $backup 'Restore.txt'))
                foreach ($folder in @("$backup\mods\GameShark", "$backup\mods", "$backup\menyooStuff\plugins", "$backup\menyooStuff", $backup)) {
                    if ([IO.Directory]::Exists($folder)) { [IO.Directory]::Delete($folder) }
                }
            } catch { Write-Warning "Some staging files remain in $backup." }
        }
        throw "Install failed. $cause Previous files are intact. Check permissions and try again."
    }
    if ($previous.Count) { Write-Output "For manual rollback, follow $backup\Restore.txt." }
    else { [IO.Directory]::Delete($backup) } # Empty staging folder only.
}
Write-Output "$displayName is installed in $root. Other players and settings are unchanged."
Write-Output "Enable Digamma.dll in VODKA and plugins in Menyoo DX12 trainer mode. Select the shark fin in iFruit."
