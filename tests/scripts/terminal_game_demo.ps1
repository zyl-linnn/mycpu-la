param(
    [string]$BuildDir = ".\\build"
)

$ErrorActionPreference = "Stop"

function Assert-LastExitCode {
    param([string]$Step)
    if ($LASTEXITCODE -ne 0) {
        throw "[$Step] failed with exit code $LASTEXITCODE"
    }
}

Write-Host "[terminal-game-demo] configure"
cmake -S . -B $BuildDir
Assert-LastExitCode "cmake configure"

Write-Host "[terminal-game-demo] build"
cmake --build $BuildDir --config Release
Assert-LastExitCode "cmake build"

$exe = Join-Path $BuildDir "Release\\mycpu_la.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    $exe = Join-Path $BuildDir "mycpu_la.exe"
}
if (-not (Test-Path -LiteralPath $exe)) {
    throw "mycpu_la executable not found"
}

New-Item -ItemType Directory -Force -Path ".\\tests\\tmp" | Out-Null
$logPath = ".\\tests\\tmp\\terminal_game_demo.log"

Write-Host "[terminal-game-demo] run scripted game"
& $exe --terminal-game-demo 2>&1 | Tee-Object -FilePath $logPath
Assert-LastExitCode "terminal-game-demo"

Write-Host "[terminal-game-demo] PASS"
