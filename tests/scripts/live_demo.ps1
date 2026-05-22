param(
    [string]$RootPath = (Join-Path $PSScriptRoot '..\..'),
    [int]$Port = 8123,
    [int]$GdbPort = 9016,
    [string]$LiveReportPath = '.\tests\tmp\live-demo.json'
)

$ErrorActionPreference = 'Stop'

Set-Location $RootPath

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

function New-State {
    return [ordered]@{
        generatedAt = (Get-Date).ToString('s')
        project = 'mycpu-la'
        mode = 'live-demo'
        stage = 'starting'
        gates = [ordered]@{}
        metrics = [ordered]@{}
        timeline = [System.Collections.ArrayList]::new()
        summary = [ordered]@{
            gateTotal = 0
            gatePass = 0
            gateFail = 0
            gateUnknown = 0
            completion = 0
            eventCount = 0
            lastStep = ''
            lastStatus = ''
            lastDetail = ''
        }
    }
}

function Add-TimelineEntry {
    param(
        [hashtable]$State,
        [string]$Step,
        [string]$Status,
        [string]$Detail
    )

    $entry = [ordered]@{
        time = (Get-Date).ToString('HH:mm:ss')
        step = $Step
        status = $Status
        detail = $Detail
    }
    [void]$State.timeline.Add($entry)
    $State.generatedAt = (Get-Date).ToString('s')
}

function Update-Summary {
    param([hashtable]$State)

    $gateValues = @($State.gates.Values)
    $passCount = 0
    $failCount = 0
    $unknownCount = 0
    foreach ($value in $gateValues) {
        $text = [string]$value
        switch ($text.Trim().ToUpperInvariant()) {
            'PASS' { ++$passCount }
            'FAIL' { ++$failCount }
            default { ++$unknownCount }
        }
    }

    $timeline = $State.timeline
    $lastEntry = $null
    if ($timeline.Count -gt 0) {
        $lastEntry = $timeline[$timeline.Count - 1]
    }

    $gateTotal = $gateValues.Count
    $completion = if ($gateTotal -gt 0) { [math]::Round(($passCount / $gateTotal) * 100) } else { 0 }
    $State.summary = [ordered]@{
        gateTotal = $gateTotal
        gatePass = $passCount
        gateFail = $failCount
        gateUnknown = $unknownCount
        completion = $completion
        eventCount = $timeline.Count
        lastStep = if ($null -ne $lastEntry) { $lastEntry.step } else { '' }
        lastStatus = if ($null -ne $lastEntry) { $lastEntry.status } else { '' }
        lastDetail = if ($null -ne $lastEntry) { $lastEntry.detail } else { '' }
    }
}

function Read-PreviewLines {
    param(
        [string]$Path,
        [int]$MaxLines = 12,
        [string[]]$Encodings = @('Unicode', 'UTF8', 'ASCII')
    )

    if (-not (Test-Path -LiteralPath $Path)) {
        return @()
    }

    $text = $null
    foreach ($encoding in $Encodings) {
        try {
            $text = Get-Content -LiteralPath $Path -Raw -Encoding $encoding
            if (-not [string]::IsNullOrWhiteSpace($text)) {
                break
            }
        } catch {
        }
    }

    if ([string]::IsNullOrWhiteSpace($text)) {
        return @()
    }

    $lines = $text -split "`r?`n" | Where-Object { $_.Trim().Length -gt 0 }
    if ($MaxLines -gt 0 -and $lines.Count -gt $MaxLines) {
        return @($lines[0..($MaxLines - 1)])
    }
    return @($lines)
}

function Get-TerminalGameScreenLines {
    param(
        [string]$Path,
        [int]$MaxLines = 16
    )

    $lines = Read-PreviewLines -Path $Path -MaxLines 0
    if ($lines.Count -eq 0) {
        return @()
    }

    $lastStep = -1
    for ($i = 0; $i -lt $lines.Count; ++$i) {
        if ($lines[$i] -match '^\[terminal-game\] step=') {
            $lastStep = $i
        }
    }

    if ($lastStep -lt 0) {
        return @()
    }

    $screen = New-Object System.Collections.Generic.List[string]
    for ($j = $lastStep + 1; $j -lt $lines.Count; ++$j) {
        $line = $lines[$j].TrimEnd()
        if ($line -match '^\[terminal-game\] command=' -or $line -match '^\[INFO\] terminal game result:' -or $line -match '^\[INFO\] terminal game started') {
            break
        }
        if ([string]::IsNullOrWhiteSpace($line)) {
            continue
        }
        [void]$screen.Add($line)
        if ($MaxLines -gt 0 -and $screen.Count -ge $MaxLines) {
            break
        }
    }

    return @($screen)
}

function New-PreviewArtifact {
    param(
        [string]$Title,
        [string]$Kind,
        [string[]]$Lines
    )

    $normalized = @($Lines)
    return [ordered]@{
        title = $Title
        kind = $Kind
        lineCount = $normalized.Count
        text = ($normalized -join "`n")
    }
}

function Save-State {
    param([hashtable]$State)
    Update-Summary -State $State
    $dir = Split-Path -Path $LiveReportPath -Parent
    if (-not [string]::IsNullOrWhiteSpace($dir)) {
        New-Item -ItemType Directory -Force -Path $dir | Out-Null
    }
    $json = $State | ConvertTo-Json -Depth 8
    Set-Content -LiteralPath $LiveReportPath -Value $json -Encoding UTF8
}

function Invoke-GdbSmoke {
    param([string]$ExePath, [int]$Port)

    $proc = Start-Process -FilePath $ExePath -ArgumentList "--gdb-port=$Port", '--max-cycles=100000000' -PassThru
    try {
        function Send-GdbPacket {
            param(
                [string]$payload,
                [System.IO.Stream]$Stream
            )
            $sum = 0
            foreach ($c in [System.Text.Encoding]::ASCII.GetBytes($payload)) {
                $sum = ($sum + $c) -band 0xFF
            }
            $packet = '$' + $payload + '#' + ('{0:x2}' -f $sum)
            $bytes = [System.Text.Encoding]::ASCII.GetBytes($packet)
            $Stream.Write($bytes, 0, $bytes.Length)
            $Stream.Flush()
        }

        function Read-GdbPacket {
            param(
                [System.IO.Stream]$Stream,
                [switch]$NoAck
            )
            $Stream.ReadTimeout = 3000
            $b = $Stream.ReadByte()
            if ($b -eq 43) {
                $b = $Stream.ReadByte()
            }
            while ($b -ne 36) {
                $b = $Stream.ReadByte()
                if ($b -lt 0) {
                    throw 'packet start not found'
                }
            }
            $sb = New-Object System.Text.StringBuilder
            while (($b = $Stream.ReadByte()) -ge 0) {
                if ($b -eq 35) {
                    break
                }
                [void]$sb.Append([char]$b)
            }
            [void]$Stream.ReadByte()
            [void]$Stream.ReadByte()
            if (-not $NoAck) {
                $Stream.WriteByte(43)
                $Stream.Flush()
            }
            return $sb.ToString()
        }

        $attempts = 0
        while ($attempts -lt 3) {
            $client = $null
            $stream = $null
            try {
                $client = New-Object System.Net.Sockets.TcpClient
                for ($wait = 0; $wait -lt 100; ++$wait) {
                    try {
                        $client.Connect('127.0.0.1', $Port)
                        if ($client.Connected) {
                            break
                        }
                    } catch {
                        if ($client.Connected) {
                            break
                        }
                        Start-Sleep -Milliseconds 50
                    }
                }
                if (-not $client.Connected) {
                    throw "gdb connect failed on 127.0.0.1:$Port"
                }

                $stream = $client.GetStream()

                Send-GdbPacket 'qSupported' $stream
                $resp = Read-GdbPacket -Stream $stream
                if ($resp -notmatch 'PacketSize=4000') {
                    throw "gdb qSupported response unexpected: $resp"
                }

                Send-GdbPacket 'QStartNoAckMode' $stream
                $resp = Read-GdbPacket -Stream $stream -NoAck
				if ($resp -like 'PacketSize=*') {
					$resp = Read-GdbPacket -Stream $stream -NoAck
				}
                if ($resp -ne 'OK') {
                    throw "gdb QStartNoAckMode failed: $resp"
                }

                Send-GdbPacket 'P1=8877665544332211' $stream
                $resp = Read-GdbPacket -Stream $stream -NoAck
                if ($resp -ne 'OK') {
                    throw "gdb P write failed: $resp"
                }

                Send-GdbPacket 'p1' $stream
                $resp = Read-GdbPacket -Stream $stream -NoAck
                if ($resp -ne '8877665544332211') {
                    throw "gdb p read mismatch: $resp"
                }

                Send-GdbPacket 'M1c000000,4:11223344' $stream
                $resp = Read-GdbPacket -Stream $stream -NoAck
                if ($resp -ne 'OK') {
                    throw "gdb M write failed: $resp"
                }

                Send-GdbPacket 'P20=0000001c00000000' $stream
                $resp = Read-GdbPacket -Stream $stream -NoAck
                if ($resp -ne 'OK') {
                    throw "gdb PC setup failed: $resp"
                }

                Send-GdbPacket 'm1c000000,4' $stream
                $resp = Read-GdbPacket -Stream $stream -NoAck
                if ($resp -ne '11223344') {
                    throw "gdb m read mismatch: $resp"
                }

                break
            } catch {
                ++$attempts
                if ($attempts -ge 3) {
                    throw
                }
            } finally {
                if ($null -ne $stream) {
                    $stream.Close()
                }
                if ($null -ne $client) {
                    $client.Close()
                }
            }
        }
    } finally {
        try { Stop-Process -Id $proc.Id -Force } catch {}
    }
}

$state = New-State
Update-Summary -State $state
Save-State -State $state

$serverProc = Start-Process powershell -PassThru -ArgumentList @(
    '-NoProfile',
    '-ExecutionPolicy', 'Bypass',
    '-File', (Join-Path $RootPath 'tests\scripts\serve_static.ps1'),
    '-RootPath', $RootPath,
    '-Port', "$Port"
)

try {
    $exe = Resolve-ExePath

    Add-TimelineEntry -State $state -Step 'server' -Status 'PASS' -Detail "static server started on http://127.0.0.1:$Port/"
    Update-Summary -State $state
    $state.stage = 'gdb-smoke'
    Save-State -State $state

    Add-TimelineEntry -State $state -Step 'gdb-stub' -Status 'RUNNING' -Detail "starting smoke on port $GdbPort"
    Update-Summary -State $state
    Save-State -State $state
    Invoke-GdbSmoke -ExePath $exe -Port $GdbPort
    Add-TimelineEntry -State $state -Step 'gdb-stub' -Status 'PASS' -Detail 'register and memory write/read smoke completed'
    $state.gates.gdb_stub = 'PASS'
    Update-Summary -State $state
    Save-State -State $state

    $demoLog = Join-Path $RootPath 'tests\tmp\demo_full.log'
    Add-TimelineEntry -State $state -Step 'program-output' -Status 'RUNNING' -Detail 'running built-in demo output smoke'
    Update-Summary -State $state
    Save-State -State $state
    & $exe --demo 2>&1 | Tee-Object -FilePath $demoLog
    if ($LASTEXITCODE -ne 0) { throw "demo smoke failed with exit code $LASTEXITCODE" }
    Add-TimelineEntry -State $state -Step 'program-output' -Status 'PASS' -Detail 'built-in demo output smoke completed'
    $state.metrics.program_output = 'PASS'
    Update-Summary -State $state
    Save-State -State $state

    $pipelinePreview = Join-Path $RootPath 'tests\tmp\pipeline_preview.kv'
    Add-TimelineEntry -State $state -Step 'pipeline-output' -Status 'RUNNING' -Detail 'generating pipeline trace preview'
    Update-Summary -State $state
    Save-State -State $state
    & .\tests\scripts\qemu_trace_compare.ps1 -TracePath .\tests\expected\quick_ref_qemu_style.kv -Mode pipeline -MaxCycles 8 -SkipBuild -PreparedTracePath $pipelinePreview | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "pipeline trace preview failed with exit code $LASTEXITCODE" }
    Add-TimelineEntry -State $state -Step 'pipeline-output' -Status 'PASS' -Detail 'pipeline trace preview generated'
    $state.metrics.pipeline_output = 'PASS'
    Update-Summary -State $state
    Save-State -State $state

    $terminalLog = Join-Path $RootPath 'tests\tmp\terminal_game_demo.log'
    Add-TimelineEntry -State $state -Step 'terminal-game' -Status 'RUNNING' -Detail 'running scripted terminal demo'
    Update-Summary -State $state
    Save-State -State $state
    & $exe --terminal-game-demo 2>&1 | Tee-Object -FilePath $terminalLog
    if ($LASTEXITCODE -ne 0) { throw "terminal-game-demo failed with exit code $LASTEXITCODE" }
    Add-TimelineEntry -State $state -Step 'terminal-game' -Status 'PASS' -Detail 'scripted terminal demo reached the goal'
    $state.gates.terminal_game_demo = 'PASS'
    Update-Summary -State $state
    Save-State -State $state

    Add-TimelineEntry -State $state -Step 'webviz-export' -Status 'RUNNING' -Detail 'refreshing report JSON'
    Update-Summary -State $state
    Save-State -State $state
    & .\tests\scripts\export_webviz_report.ps1 -SourceFolder .\tests\tmp -OutputPath .\webviz\sample-report.json | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "webviz export failed with exit code $LASTEXITCODE" }
    $report = Get-Content -LiteralPath .\webviz\sample-report.json -Raw | ConvertFrom-Json
    $state.gates.run_all = $report.gates.run_all
    $state.gates.demo_full = $report.gates.demo_full
    $state.gates.delivery_gate = $report.gates.delivery_gate
    $state.gates.webviz_export = 'PASS'
    $state.metrics.run_all = $report.gates.run_all
    $state.metrics.demo_full = $report.gates.demo_full
    $state.metrics.program_output = $report.metrics.program_output
    $state.metrics.pipeline_output = $report.metrics.pipeline_output
    $state.metrics.delivery_gate = $report.gates.delivery_gate
    $state.metrics.webviz_export = 'PASS'
    $state.metrics.gdb = 'PASS'
    $state.metrics.terminal_game = 'PASS'
    $state.stage = 'ready'
    Add-TimelineEntry -State $state -Step 'webviz-export' -Status 'PASS' -Detail 'webviz sample report refreshed'
    Update-Summary -State $state
    Save-State -State $state

    $demoUrl = "http://127.0.0.1:$Port/webviz/index.html?report=../tests/tmp/live-demo.json&refresh=1000&live=1"
    try {
        Start-Process $demoUrl | Out-Null
    } catch {
        Write-Host "[live-demo] browser auto-open failed: $($_.Exception.Message)"
    }

    Write-Host "[live-demo] Open $demoUrl"
    Write-Host '[live-demo] Press Ctrl+C to stop the demo server'
    while ($true) {
        Start-Sleep -Seconds 1
    }
} finally {
    if ($null -ne $serverProc) {
        try { Stop-Process -Id $serverProc.Id -Force } catch {}
    }
}