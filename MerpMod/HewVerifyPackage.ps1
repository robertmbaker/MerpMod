param(
    [Parameter(Mandatory=$true)][string]$TestRom,
    [Parameter(Mandatory=$true)][string]$Stage,
    [Parameter(Mandatory=$true)][string]$TargetRom,
    [Parameter(Mandatory=$true)][string]$BuildConfig,
    [Parameter(Mandatory=$true)][string]$Oem
)
$ErrorActionPreference = 'Stop'
try {
    $started = (Get-Item -LiteralPath (Join-Path $Stage 'package.started')).LastWriteTimeUtc
    $stock = Get-Item -LiteralPath $Oem
    $stockHash = (Get-FileHash -LiteralPath $stock.FullName -Algorithm SHA256).Hash
    $patched = Get-Item -LiteralPath (Join-Path $Stage 'patched.bin')
    if ($stock.Length -eq 0 -or $patched.Length -ne $stock.Length -or
        (Get-FileHash -LiteralPath $patched.FullName -Algorithm SHA256).Hash -eq $stockHash) {
        throw 'Patched ROM is unchanged from OEM or is the wrong size.'
    }
    foreach ($name in @('oem.bin', 'reverted.bin')) {
        if ((Get-FileHash -LiteralPath (Join-Path $Stage $name) -Algorithm SHA256).Hash -ne $stockHash) {
            throw "$name does not match the original OEM ROM."
        }
    }

    # SharpTune copies this patch only after its definition step succeeds.
    $finalDir = Join-Path (Join-Path $TestRom $BuildConfig) $TargetRom
    $patches = @(Get-ChildItem -LiteralPath $finalDir -File -Filter '*.patch' | Where-Object {
        $_.Name.StartsWith("$TargetRom.", [StringComparison]::OrdinalIgnoreCase) -and
        $_.Length -gt 0 -and $_.LastWriteTimeUtc -ge $started
    })
    if ($patches.Count -ne 1) { throw 'Expected one fresh final SharpTune patch.' }
    $final = $patches[0]
    $generated = Get-Item -LiteralPath (Join-Path $TestRom $final.Name)
    if ($generated.LastWriteTimeUtc -lt $started -or
        (Get-FileHash -LiteralPath $generated.FullName -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath $final.FullName -Algorithm SHA256).Hash) {
        throw 'Final patch does not match the current SharpTune output.'
    }
    if ($TargetRom -eq 'A2TB000N') {
        $defs = $stock.Directory.Parent.Parent.FullName
        $logger = Join-Path $defs ("SubaruDefs\RomRaider\logger\MerpMod\{0}\{0}.xml" -f $final.BaseName)
        & (Join-Path $PSScriptRoot 'tools\VerifyKnockSlots.ps1') -Image $patched.FullName -Logger $logger -StartedUtc $started
    }
    Copy-Item -LiteralPath $final.FullName -Destination (Join-Path $Stage $final.Name)
    exit 0
} catch {
    [Console]::Error.WriteLine("[ERROR] SharpTune package verification failed: $($_.Exception.Message) ROM not published.")
    exit 1
}
