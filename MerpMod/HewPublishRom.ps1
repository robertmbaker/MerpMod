# Publish by same-volume replacement, never by overwriting the live ROM in place.
param([string]$Source, [string]$Destination, [string]$Backup)
$ErrorActionPreference = 'Stop'
$temp = $null
try {
    $Destination = [IO.Path]::GetFullPath($Destination)
    $temp = $Destination + '.' + [Guid]::NewGuid().ToString('N') + '.new'
    [IO.File]::Copy($Source, $temp, $false)
    $sourceHash = (Get-FileHash -LiteralPath $Source -Algorithm SHA256).Hash
    $copyHash = (Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash
    if ($sourceHash -ne $copyHash) { throw 'Publication copy checksum mismatch' }
    if ([IO.File]::Exists($Destination)) {
        [IO.File]::Replace($temp, $Destination, $Backup)
    } else {
        [IO.File]::Move($temp, $Destination)
    }
    Write-Output '[UPDATE] Verified ROM published.'
    exit 0
} catch {
    [Console]::Error.WriteLine('[ERROR] ROM publication failed: ' + $_.Exception.Message)
    exit 1
} finally {
    if ($temp -and [IO.File]::Exists($temp)) { [IO.File]::Delete($temp) }
}
