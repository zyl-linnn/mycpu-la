$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..\..')

function Assert-LastExitCode([string]$stepName) {
    if ($LASTEXITCODE -ne 0) {
        throw "$stepName failed with exit code $LASTEXITCODE"
    }
}

$cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
$cmake = $null
if ($cmakeCmd) {
    $cmake = $cmakeCmd.Source
}
if (-not $cmake) {
    $fallback = 'C:\Program Files\CMake\bin\cmake.exe'
    if (Test-Path $fallback) {
        $cmake = $fallback
    } else {
        throw 'cmake not found. Please reopen terminal or follow docs/setup-windows.md'
    }
}

function Resolve-ExePath {
    $candidates = @(
        '.\build\Debug\mycpu_la.exe',
        '.\build\Release\mycpu_la.exe',
        '.\build\mycpu_la.exe'
    )

    foreach ($p in $candidates) {
        if (Test-Path $p) {
            return $p
        }
    }

    throw 'mycpu_la executable not found under build output paths'
}

Write-Host "[demo] configure"
& $cmake -S . -B build | Out-Host
Assert-LastExitCode 'configure'

Write-Host "[demo] build"
& $cmake --build build --config Debug | Out-Host
Assert-LastExitCode 'build'

$exe = Resolve-ExePath

Write-Host "[demo] full built-in demo"
& $exe --demo | Out-Host
Assert-LastExitCode 'demo'

Write-Host "[demo] built-in selftest"
& $exe --selftest | Out-Host
Assert-LastExitCode 'selftest'

Write-Host "[demo] difftest roundtrip"
& $exe --max-cycles=32 --difftest-dump=.\tests\expected\quick_ref.csv | Out-Host
Assert-LastExitCode 'difftest-dump'
& $exe --max-cycles=32 --difftest-compare=.\tests\expected\quick_ref.csv | Out-Host
Assert-LastExitCode 'difftest-compare'

Write-Host "[demo] done"
