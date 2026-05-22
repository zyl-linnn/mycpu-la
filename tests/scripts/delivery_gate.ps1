$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..\..')

function Assert-LastExitCode([string]$stepName) {
    if ($LASTEXITCODE -ne 0) {
        throw "$stepName failed with exit code $LASTEXITCODE"
    }
}

$startedAt = Get-Date
$summaryPath = '.\tests\tmp\delivery_gate_summary.txt'
New-Item -ItemType Directory -Path '.\tests\tmp' -Force | Out-Null

Write-Host "[delivery] run regression gate (run_all.ps1)"
& .\tests\scripts\run_all.ps1 | Out-Host
Assert-LastExitCode 'run_all.ps1'

Write-Host "[delivery] run demo gate (demo_full.ps1)"
& .\tests\scripts\demo_full.ps1 | Out-Host
Assert-LastExitCode 'demo_full.ps1'

$endedAt = Get-Date
$lines = @(
    "delivery_gate: PASS",
    "started_at: $($startedAt.ToString('yyyy-MM-dd HH:mm:ss'))",
    "ended_at:   $($endedAt.ToString('yyyy-MM-dd HH:mm:ss'))",
    "duration_s: $([int]($endedAt - $startedAt).TotalSeconds)",
    "gates:",
    "  - run_all.ps1",
    "  - demo_full.ps1"
)
Set-Content -Path $summaryPath -Value $lines -Encoding ascii
Write-Host "[delivery] summary: $summaryPath"
Write-Host "[delivery] pass"
