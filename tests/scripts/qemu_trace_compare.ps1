param(
    [string]$TracePath,

    [string]$ElfPath,

    [ValidateSet('single', 'pipeline')]
    [string]$Mode = 'pipeline',

    [UInt64]$MaxCycles = 100000,

    [string]$QemuCommand,

    [string]$QemuExe,

    [Alias('QemuArg')]
    [string[]]$QemuArgs = @(),

    [string]$QemuTracePath,

    [string]$QemuStartPc,

    [string]$RawTracePath = '.\tests\tmp\qemu_raw.log',

    [string]$PreparedTracePath = '.\tests\tmp\qemu_prepared.kv',

    [string]$InitStatePath = '.\tests\tmp\qemu_init_state.kv',

    [switch]$SkipBuild
)

$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..\..')

function Assert-LastExitCode([string]$stepName) {
    if ($LASTEXITCODE -ne 0) {
        throw "$stepName failed with exit code $LASTEXITCODE"
    }
}

function Resolve-AbsolutePath([string]$path) {
    if ([string]::IsNullOrWhiteSpace($path)) {
        return $null
    }
    if (Test-Path $path) {
        return (Resolve-Path $path).Path
    }
    return [System.IO.Path]::GetFullPath($path)
}

function Normalize-Hex([string]$value) {
    $t = $value.Trim().ToLowerInvariant()
    if ($t.StartsWith('0x')) {
        $t = $t.Substring(2)
    }
    $t = $t.TrimStart('0')
    if ($t.Length -eq 0) {
        return '0x0'
    }
    return '0x' + $t
}

function Parse-UInt64Value([string]$text) {
    $t = $text.Trim()
    if ($t.StartsWith('0x') -or $t.StartsWith('0X')) {
        return [UInt64]::Parse($t.Substring(2), [System.Globalization.NumberStyles]::HexNumber)
    }
    if ($t -match '^[0-9A-Fa-f]+$' -and $t -match '[A-Fa-f]') {
        return [UInt64]::Parse($t, [System.Globalization.NumberStyles]::HexNumber)
    }
    return [UInt64]::Parse($t)
}

function Get-ElfEntryPoint([string]$path) {
    if ([string]::IsNullOrWhiteSpace($path)) {
        return $null
    }
    if (-not (Test-Path $path)) {
        throw "ELF file not found: $path"
    }

    $bytes = [System.IO.File]::ReadAllBytes((Resolve-Path $path).Path)
    if ($bytes.Length -lt 32) {
        throw "ELF file too small: $path"
    }
    if ($bytes[0] -ne 0x7F -or $bytes[1] -ne 0x45 -or $bytes[2] -ne 0x4C -or $bytes[3] -ne 0x46) {
        throw "ELF magic not found: $path"
    }
    if ($bytes[4] -ne 2 -or $bytes[5] -ne 1) {
        throw "only ELF64 little-endian is supported: $path"
    }

    $entry = [BitConverter]::ToUInt64($bytes, 24)
    return $entry
}

function New-QemuCpuBlock([UInt64]$pc) {
    $block = [ordered]@{
        pc = $pc
    }

    for ($i = 0; $i -lt 32; ++$i) {
        $block["r$i"] = '0x0'
    }

    foreach ($name in @('crmd', 'prmd', 'ecfg', 'estat', 'era', 'eentry', 'pgdl', 'tcfg')) {
        $block[$name] = '0x0'
    }

    return $block
}

function Format-QemuStateKeyValueLine($state, [UInt64]$pcValue) {
    $parts = New-Object System.Collections.Generic.List[string]
    $parts.Add(('pc=' + (Normalize-Hex ('0x{0:x}' -f $pcValue))))
    for ($r = 0; $r -lt 32; ++$r) {
        $parts.Add(("r$r=" + $state["r$r"]))
    }
    foreach ($name in @('crmd', 'prmd', 'ecfg', 'estat', 'era', 'eentry', 'pgdl', 'tcfg')) {
        $parts.Add(("$name=" + $state[$name]))
    }
    return ($parts -join ' ')
}

function Parse-QemuCpuDumpTrace(
    [string]$sourcePath,
    [string]$destPath,
    $startPcValue,
    [UInt64]$lineLimit = 0,
    [string]$initStatePath = '') {

    $current = $null
    $pending = $null
    $startState = $null
    $started = $false
    $targetPc = $null
    if ($null -ne $startPcValue) {
        $targetPc = [UInt64]$startPcValue
    }
    $foundStart = ($null -eq $targetPc)
    $lines = New-Object System.Collections.Generic.List[string]

    foreach ($line in Get-Content -Path $sourcePath) {
        $t = $line.Trim()
        if ($t.Length -eq 0) {
            continue
        }

        if ($t -match '^PC=([0-9A-Fa-f]+)') {
            if ($null -ne $current) {
                if (-not $started) {
                    if ($null -eq $targetPc -or $current.pc -eq $targetPc) {
                        $started = $true
                        $foundStart = $true
                        $pending = $current
                        $startState = $current
                    }
                } else {
                    if ($null -eq $pending) {
                        $pending = $current
                    } else {
                        $lines.Add((Format-QemuStateKeyValueLine $current $pending.pc))
                        $pending = $current
                        if ($lineLimit -gt 0 -and [UInt64]$lines.Count -ge $lineLimit) {
                            break
                        }
                    }
                }
            }

            $current = New-QemuCpuBlock ([UInt64]::Parse($Matches[1], [System.Globalization.NumberStyles]::HexNumber))
            continue
        }

        if ($null -eq $current) {
            continue
        }

        if ($t -match '^GPR\d+:\s*(.*)$') {
            $tokens = $Matches[1] -split '\s+' | Where-Object { $_.Length -gt 0 }
            for ($i = 0; $i + 1 -lt $tokens.Count; $i += 2) {
                $regToken = $tokens[$i]
                $valueToken = $tokens[$i + 1]
                if ($regToken -match '^[rRxX](\d+)$') {
                    $current["r$($Matches[1])"] = Normalize-Hex $valueToken
                }
            }
            continue
        }

        if ($t -match '^CSR\d+:\s*(.*)$') {
            $tokens = $Matches[1] -split '\s+' | Where-Object { $_.Length -gt 0 }
            for ($i = 0; $i + 1 -lt $tokens.Count; $i += 2) {
                $name = $tokens[$i].Trim().ToLowerInvariant()
                $value = Normalize-Hex $tokens[$i + 1]
                switch ($name) {
                    'crmd' { $current.crmd = $value }
                    'prmd' { $current.prmd = $value }
                    'ecfg' { $current.ecfg = $value }
                    'estat' { $current.estat = $value }
                    'era' { $current.era = $value }
                    'eentry' { $current.eentry = $value }
                    'pgdl' { $current.pgdl = $value }
                    'tcfg' { $current.tcfg = $value }
                }
            }
        }
    }

    if (-not $foundStart) {
        throw "QEMU start pc not found in dump: $(Normalize-Hex ('0x' + ('{0:x}' -f $targetPc)))"
    }

    if ($lines.Count -eq 0) {
        throw 'QEMU CPU dump ended before a comparable state was available'
    }

    $destDir = Split-Path -Parent $destPath
    if (-not [string]::IsNullOrWhiteSpace($destDir)) {
        New-Item -ItemType Directory -Path $destDir -Force | Out-Null
    }
    Set-Content -Path $destPath -Value $lines -Encoding ascii

    if (-not [string]::IsNullOrWhiteSpace($initStatePath) -and $null -ne $startState) {
        $initDir = Split-Path -Parent $initStatePath
        if (-not [string]::IsNullOrWhiteSpace($initDir)) {
            New-Item -ItemType Directory -Path $initDir -Force | Out-Null
        }
        Set-Content -Path $initStatePath -Value (Format-QemuStateKeyValueLine $startState $startState.pc) -Encoding ascii
    }

    return $lines.Count
}

function Get-TraceKind([string]$path) {
    if (-not (Test-Path $path)) {
        throw "trace file not found: $path"
    }

    $line = Get-Content -Path $path | Where-Object {
        $t = $_.Trim()
        $t.Length -gt 0 -and -not $t.StartsWith('#')
    } | Select-Object -First 1

    if ($null -eq $line) {
        throw "trace file is empty: $path"
    }

    if ($line -match '^\s*PC=[0-9A-Fa-f]+\s+FCSR0\b' -or $line -match '^\s*GPR\d+:' -or $line -match '^\s*CSR\d+:') {
        return 'qemu-cpu'
    }

    if ($line.Contains(',') -and -not $line.Contains('=')) {
        return 'csv'
    }
    return 'text'
}

function Prepare-KeyValueTrace([string]$sourcePath, [string]$destPath, [string]$startPcText, [string]$elfPath, [UInt64]$lineLimit = 0, [string]$initStatePath = '') {
    $kind = Get-TraceKind $sourcePath
    if ($kind -eq 'qemu-cpu') {
        $startPc = $null
        if (-not [string]::IsNullOrWhiteSpace($startPcText)) {
            $startPc = Parse-UInt64Value $startPcText
        } elseif (-not [string]::IsNullOrWhiteSpace($elfPath)) {
            $entry = Get-ElfEntryPoint $elfPath
            if ($null -ne $entry) {
                $startPc = $entry
            }
        }

        return Parse-QemuCpuDumpTrace $sourcePath $destPath $startPc $lineLimit $initStatePath
    }

    $all = Get-Content -Path $sourcePath
    if ($null -eq $all -or $all.Count -eq 0) {
        throw "trace source has no content: $sourcePath"
    }

    $picked = foreach ($line in $all) {
        $t = $line.Trim()
        if ($t.Length -eq 0 -or $t.StartsWith('#')) {
            continue
        }
        if ($t -match '(?i)pc\s*=') {
            if (($t -match '(?i)(r31|x31)\s*=') -and ($t -match '(?i)(r0|x0)\s*=')) {
                $t
            }
        }
    }

    if ($null -eq $picked -or $picked.Count -eq 0) {
        throw "no usable key=value state lines found in: $sourcePath"
    }

    $destDir = Split-Path -Parent $destPath
    if (-not [string]::IsNullOrWhiteSpace($destDir)) {
        New-Item -ItemType Directory -Path $destDir -Force | Out-Null
    }
    Set-Content -Path $destPath -Value $picked -Encoding ascii
    return $picked.Count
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

if ([string]::IsNullOrWhiteSpace($TracePath) -and
    [string]::IsNullOrWhiteSpace($ElfPath) -and
    [string]::IsNullOrWhiteSpace($QemuCommand) -and
    [string]::IsNullOrWhiteSpace($QemuExe) -and
    [string]::IsNullOrWhiteSpace($QemuTracePath)) {
    throw 'please provide at least one input: -TracePath, -ElfPath, -QemuCommand, -QemuExe, or -QemuTracePath'
}

New-Item -ItemType Directory -Path '.\tests\tmp' -Force | Out-Null

if (-not [string]::IsNullOrWhiteSpace($QemuExe)) {
    Write-Host "[qemu-compare] run qemu executable"
    $rawDir = Split-Path -Parent $RawTracePath
    if (-not [string]::IsNullOrWhiteSpace($rawDir)) {
        New-Item -ItemType Directory -Path $rawDir -Force | Out-Null
    }
    & $QemuExe @QemuArgs 2>&1 | Tee-Object -FilePath $RawTracePath | Out-Host
    Assert-LastExitCode 'qemu executable'
} elseif (-not [string]::IsNullOrWhiteSpace($QemuCommand)) {
    Write-Host "[qemu-compare] run qemu command"
    $rawDir = Split-Path -Parent $RawTracePath
    if (-not [string]::IsNullOrWhiteSpace($rawDir)) {
        New-Item -ItemType Directory -Path $rawDir -Force | Out-Null
    }
    cmd.exe /c $QemuCommand 2>&1 | Tee-Object -FilePath $RawTracePath | Out-Host
    Assert-LastExitCode 'qemu command'
}

$sourceTracePath = $null
if (-not [string]::IsNullOrWhiteSpace($QemuTracePath)) {
    if (-not (Test-Path $QemuTracePath)) {
        if ((-not [string]::IsNullOrWhiteSpace($QemuExe) -or -not [string]::IsNullOrWhiteSpace($QemuCommand)) -and (Test-Path $RawTracePath)) {
            Write-Host "[qemu-compare] QEMU trace file not found after command, falling back to raw stdout trace"
            $sourceTracePath = (Resolve-Path $RawTracePath).Path
        } else {
            throw "QEMU trace file not found: $QemuTracePath"
        }
    } else {
        $sourceTracePath = (Resolve-Path $QemuTracePath).Path
    }
} elseif (-not [string]::IsNullOrWhiteSpace($QemuExe)) {
    if (-not (Test-Path $RawTracePath)) {
        throw "QEMU raw trace not found after executable run: $RawTracePath"
    }
    $sourceTracePath = (Resolve-Path $RawTracePath).Path
} elseif (-not [string]::IsNullOrWhiteSpace($QemuCommand)) {
    if (-not (Test-Path $RawTracePath)) {
        throw "QEMU raw trace not found after command: $RawTracePath"
    }
    $sourceTracePath = (Resolve-Path $RawTracePath).Path
} elseif (-not [string]::IsNullOrWhiteSpace($TracePath)) {
    if (-not (Test-Path $TracePath)) {
        throw "trace file not found: $TracePath"
    }
    $sourceTracePath = (Resolve-Path $TracePath).Path
}

if (-not [string]::IsNullOrWhiteSpace($ElfPath)) {
    $ElfPath = Resolve-AbsolutePath $ElfPath
}

Write-Host "[qemu-compare] source trace: $sourceTracePath"

$traceKind = Get-TraceKind $sourceTracePath
$trace = $sourceTracePath
$initStateAbs = $null
if ($traceKind -ne 'csv') {
    $preparedAbs = Resolve-AbsolutePath $PreparedTracePath
    $effectiveLineLimit = $MaxCycles
    if ($traceKind -eq 'qemu-cpu' -and $Mode -eq 'pipeline') {
        if ($MaxCycles -gt 4) {
            $effectiveLineLimit = [UInt64]($MaxCycles - 4)
        } else {
            $effectiveLineLimit = [UInt64]0
        }
    }
    if ($traceKind -eq 'qemu-cpu') {
        $initStateAbs = Resolve-AbsolutePath $InitStatePath
    }
    $count = Prepare-KeyValueTrace $sourceTracePath $preparedAbs $QemuStartPc $ElfPath $effectiveLineLimit $initStateAbs
    $trace = $preparedAbs
    Write-Host "[qemu-compare] prepared key=value trace: $trace ($count steps)"
    $head = Get-Content -Path $trace | Select-Object -First 1
    if ($head) {
        Write-Host "[qemu-compare] first step: $head"
    }
} else {
    Write-Host "[qemu-compare] using csv trace: $trace"
}

if (-not $SkipBuild) {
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

    Write-Host "[qemu-compare] configure"
    & $cmake -S . -B build | Out-Host
    Assert-LastExitCode 'configure'

    Write-Host "[qemu-compare] build"
    & $cmake --build build --config Debug | Out-Host
    Assert-LastExitCode 'build'
}

$exe = Resolve-ExePath

Write-Host "[qemu-compare] run compare"
$cmdArgs = @("--mode=$Mode", "--max-cycles=$MaxCycles")
if (-not [string]::IsNullOrWhiteSpace($ElfPath)) {
    $cmdArgs += "--elf=$ElfPath"
}
if (-not [string]::IsNullOrWhiteSpace($initStateAbs) -and (Test-Path $initStateAbs)) {
    Write-Host "[qemu-compare] init state: $initStateAbs"
    $cmdArgs += "--init-state=$initStateAbs"
}
$cmdArgs += "--difftest-compare=$trace"
if ([string]::IsNullOrWhiteSpace($ElfPath)) {
    & $exe @cmdArgs | Out-Host
} else {
    & $exe @cmdArgs | Out-Host
}
Assert-LastExitCode 'difftest-compare'

Write-Host "[qemu-compare] pass"
