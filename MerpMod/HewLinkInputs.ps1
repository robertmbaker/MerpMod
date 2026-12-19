# Generate GNU ld inputs from the saved HEW project's actual membership.
param([string]$ProjectDir, [string]$Configuration, [string]$ProjectName)
$ErrorActionPreference = 'Stop'
try {
    $hwp = Join-Path $ProjectDir ($ProjectName + '.hwp')
    $work = Join-Path $ProjectDir ('build\' + $Configuration + '\work')
    $sources = @()
    $excluded = @{}
    $section = ''
    $sawProject = $false
    $sawExclusions = $false
    foreach ($line in [IO.File]::ReadAllLines($hwp)) {
        if ($line -match '^\[([^\]]+)\]$') {
            $section = $Matches[1]
            if ($section -eq 'PROJECT_FILES') { $sawProject = $true }
            if ($section -eq ('EXCLUDED_FILES_' + $Configuration)) { $sawExclusions = $true }
            continue
        }
        if ($section -eq 'PROJECT_FILES' -or $section -eq ('EXCLUDED_FILES_' + $Configuration)) {
            if ([string]::IsNullOrWhiteSpace($line)) { continue }
            if ($line -notmatch '^"([^"]+)"') { throw 'Unsupported HEW file record' }
            $path = $Matches[1]
            if (-not [IO.Path]::IsPathRooted($path)) { $path = Join-Path $ProjectDir $path }
            $path = [IO.Path]::GetFullPath($path)
            if ($section -eq 'PROJECT_FILES') { $sources += $path }
            else { $excluded[$path] = $true }
        }
    }
    if (-not $sawProject -or -not $sawExclusions) { throw 'Missing HEW project/configuration file section' }
    $objects = @{}
    foreach ($source in $sources) {
        $extension = [IO.Path]::GetExtension($source).ToLowerInvariant()
        if ($extension -notin @('.c', '.s') -or $excluded.ContainsKey($source)) { continue }
        if (-not [IO.File]::Exists($source)) { throw ('Project source missing: ' + $source) }
        # Generated C assembly is included by DynamicRamtunePatch, not linked standalone.
        if ($extension -eq '.c' -and [IO.File]::Exists([IO.Path]::ChangeExtension($source, '.asmflags'))) { continue }
        $leaf = [IO.Path]::GetFileNameWithoutExtension($source) + '.o'
        if ($objects.ContainsKey($leaf)) { throw ('Duplicate object leaf in HEW project: ' + $leaf) }
        if (-not [IO.File]::Exists((Join-Path $work $leaf))) { throw ('Current project object missing: ' + $leaf) }
        $objects[$leaf] = $true
    }
    if ($objects.Count -eq 0) { throw 'No current project objects' }
    $inputs = @($objects.Keys | Sort-Object | ForEach-Object { '"' + $_ + '"' })
    [IO.File]::WriteAllLines((Join-Path $work 'hew-link.rsp'), [string[]]$inputs, [Text.UTF8Encoding]::new($false))
    Write-Output ('[LINK] Selected ' + $objects.Count + ' current-project objects.')
    exit 0
} catch {
    [Console]::Error.WriteLine('[ERROR] HEW link input selection failed: ' + $_.Exception.Message)
    exit 1
}
