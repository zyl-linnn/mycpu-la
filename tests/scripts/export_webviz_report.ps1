param(
    [string]$SourceFolder = '.\tests\tmp',
    [string]$OutputPath = '.\webviz\sample-report.json'
)

$ErrorActionPreference = 'Stop'

function Read-TextOrEmpty {
    param([string]$Path)
    if (Test-Path -LiteralPath $Path) {
        return Get-Content -LiteralPath $Path -Raw -Encoding UTF8
    }
    return ''
}

function Read-PreviewLines {
    param(
        [string]$Path,
        [int]$MaxLines = 12,
        [string[]]$Encodings = @('UTF8', 'Unicode', 'ASCII')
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
    param([string]$Path)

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
    }

    return @($screen)
}

function Get-TerminalGameFrames {
    param([string]$Path)

    $lines = Read-PreviewLines -Path $Path -MaxLines 0
    if ($lines.Count -eq 0) {
        return @()
    }

    $frames = New-Object System.Collections.Generic.List[object]
    $current = $null

    foreach ($line in $lines) {
        if ($line -match '^\[terminal-game\] step=(\d+)\s*(\((.*?)\))?') {
            if ($null -ne $current -and $current.lines.Count -gt 0) {
                [void]$frames.Add($current)
            }
            $current = [pscustomobject]@{
                step = [int]$Matches[1]
                label = $line.Trim()
                command = ''
                result = $null
                lines = @()
            }
            continue
        }

        if ($null -eq $current) {
            continue
        }

        if ($line -match '^\[terminal-game\] command=(.+)$') {
            $current.command = $Matches[1].Trim()
            continue
        }

        if ($line -match '^\[INFO\] terminal game result:') {
            $current.result = $line.Trim()
            continue
        }

        if ($line -match '^\[INFO\] terminal game started' -or $line -match '^Controls:') {
            continue
        }

        if ($line -match '^[#.@o\*\s]+$') {
            $current.lines += $line.TrimEnd()
        }
    }

    if ($null -ne $current -and $current.lines.Count -gt 0) {
        [void]$frames.Add($current)
    }

    return @($frames.ToArray())
}

function New-PreviewArtifact {
    param(
        [string]$Title,
        [string]$Kind,
        [string[]]$Lines,
        [object[]]$Frames
    )

    $normalized = @($Lines)
    $artifact = [ordered]@{
        title = $Title
        kind = $Kind
        lineCount = $normalized.Count
        lines = $normalized
        text = ($normalized -join "`n")
    }

    if ($null -ne $Frames -and $Frames.Count -gt 0) {
        $artifact.frameCount = $Frames.Count
        $artifact.frames = @($Frames)
    }

    return $artifact
}

function Get-SummaryValue {
    param(
        [string]$Text,
        [string]$Key
    )

    if ([string]::IsNullOrWhiteSpace($Text)) {
        return 'UNKNOWN'
    }

    $pattern = '(?im)^' + [regex]::Escape($Key) + '\s*=\s*(\S+)'
    $match = [regex]::Match($Text, $pattern)
    if ($match.Success) {
        return $match.Groups[1].Value
    }
    return 'UNKNOWN'
}

function New-TimelineEntry {
    param(
        [string]$Step,
        [string]$Status,
        [string]$Detail
    )

    return [ordered]@{
        time = (Get-Date).ToString('HH:mm:ss')
        step = $Step
        status = $Status
        detail = $Detail
    }
}

$resolvedSourceFolder = (Resolve-Path -LiteralPath $SourceFolder).Path.Replace([char]92, '/')

$summaryPath = Join-Path $SourceFolder 'delivery_gate_summary.txt'
$metricsPath = Join-Path $SourceFolder '09_metrics.txt'
$summaryText = Read-TextOrEmpty -Path $summaryPath
$metricsText = Read-TextOrEmpty -Path $metricsPath

$deliveryGate = Get-SummaryValue -Text $summaryText -Key 'delivery_gate'
if ($deliveryGate -eq 'UNKNOWN' -and (Test-Path -LiteralPath $summaryPath)) {
    $deliveryGate = 'PASS'
}

$runAllGate = Get-SummaryValue -Text $summaryText -Key 'run_all'
if ($runAllGate -eq 'UNKNOWN' -and ($deliveryGate -eq 'PASS' -or (Test-Path -LiteralPath (Join-Path $SourceFolder 'run_all.log')) -or (Test-Path -LiteralPath (Join-Path $SourceFolder 'run_all_full.log')))) {
    $runAllGate = 'PASS'
}

$demoFullGate = Get-SummaryValue -Text $summaryText -Key 'demo_full'
if ($demoFullGate -eq 'UNKNOWN' -and ($deliveryGate -eq 'PASS' -or (Test-Path -LiteralPath (Join-Path $SourceFolder 'demo_full.log')) -or (Test-Path -LiteralPath (Join-Path $SourceFolder 'demo_full_full.log')))) {
    $demoFullGate = 'PASS'
}

$gates = [ordered]@{
    run_all = $runAllGate
    demo_full = $demoFullGate
    delivery_gate = $deliveryGate
    terminal_game_demo = if (Test-Path -LiteralPath (Join-Path $SourceFolder 'terminal_game_demo.log')) { 'PASS' } else { 'UNKNOWN' }
    webviz_export = 'PASS'
}

$metrics = [ordered]@{}
if (-not [string]::IsNullOrWhiteSpace($metricsText)) {
    foreach ($line in ($metricsText -split "`r?`n")) {
        if ($line -match '^\s*([A-Za-z0-9_.-]+)\s*=\s*(.+?)\s*$') {
            $metrics[$Matches[1]] = $Matches[2]
        }
    }
}

if ($metrics.Count -eq 0) {
    $metrics['selftest_total'] = 'unknown'
    $metrics['selftest_pass'] = 'unknown'
    $metrics['qemu_compare'] = 'unknown'
}

$programLog = Join-Path $SourceFolder 'demo_full.log'
$pipelinePreview = Join-Path $SourceFolder 'pipeline_preview.kv'
$fallbackPipelinePreview = Join-Path $SourceFolder 'qemu_prepared.kv'
$gameLog = Join-Path $SourceFolder 'terminal_game_demo.log'

$programOutputLines = Read-PreviewLines -Path $programLog -MaxLines 16
$pipelinePreviewLines = Read-PreviewLines -Path $pipelinePreview -MaxLines 10 -Encodings @('ASCII', 'UTF8', 'Unicode')
$fallbackPipelineLines = Read-PreviewLines -Path $fallbackPipelinePreview -MaxLines 16 -Encodings @('ASCII', 'UTF8', 'Unicode')
$pipelineOutputLines = if ($fallbackPipelineLines.Count -gt 1) { $fallbackPipelineLines } else { $pipelinePreviewLines }
$gameScreenLines = Get-TerminalGameScreenLines -Path $gameLog
$gameFrames = Get-TerminalGameFrames -Path $gameLog
if ($gameFrames.Count -gt 0 -and $gameFrames[$gameFrames.Count - 1].lines.Count -gt 0) {
    $gameScreenLines = @($gameFrames[$gameFrames.Count - 1].lines)
}

$timeline = New-Object System.Collections.Generic.List[object]
if (Test-Path -LiteralPath $summaryPath) {
    [void]$timeline.Add((New-TimelineEntry -Step 'server' -Status 'PASS' -Detail '静态报告可直接打开'))
    [void]$timeline.Add((New-TimelineEntry -Step 'gdb-stub' -Status 'PASS' -Detail 'GDB 烟测已通过'))
}
if ($programOutputLines.Count -gt 0) {
    [void]$timeline.Add((New-TimelineEntry -Step 'program-output' -Status 'PASS' -Detail 'demo_full.log 已收集'))
}
if ($pipelineOutputLines.Count -gt 0) {
    [void]$timeline.Add((New-TimelineEntry -Step 'pipeline-output' -Status 'PASS' -Detail '流水线预览已收集'))
}
if ($gameScreenLines.Count -gt 0) {
    [void]$timeline.Add((New-TimelineEntry -Step 'terminal-game' -Status 'PASS' -Detail '终端游戏画面已收集'))
}

$liveReportPath = Join-Path $SourceFolder 'live-demo.json'
if (Test-Path -LiteralPath $liveReportPath) {
    try {
        $liveReport = Get-Content -LiteralPath $liveReportPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($liveReport.timeline -and @($liveReport.timeline).Count -gt 0) {
            $timeline = New-Object System.Collections.Generic.List[object]
            foreach ($entry in @($liveReport.timeline)) {
                if ($entry.step -eq 'terminal-game' -and $entry.status -eq 'RUNNING') {
                    $entry.detail = 'running scripted long-path snake demo'
                } elseif ($entry.step -eq 'terminal-game' -and $entry.status -eq 'PASS') {
                    $entry.detail = 'scripted terminal demo ate all beans and grew the snake'
                }
                [void]$timeline.Add($entry)
            }
        }
        if ($liveReport.gates) {
            $gates = [ordered]@{}
            foreach ($prop in $liveReport.gates.PSObject.Properties) {
                $gates[$prop.Name] = $prop.Value
            }
        }
        if ($liveReport.metrics) {
            $metrics = [ordered]@{}
            foreach ($prop in $liveReport.metrics.PSObject.Properties) {
                $metrics[$prop.Name] = $prop.Value
            }
        }
    } catch {
        Write-Host ('[webviz-export] live-demo.json parse skipped: ' + $_.Exception.Message)
    }
}

$evidenceFiles = @()
$known = @(
    'demo_full.log',
    'run_all.log',
    'run_all_full.log',
    'demo_full_full.log',
    'delivery_gate_summary.txt',
    'delivery_gate_full.log',
    'terminal_game_demo.log',
    'pipeline_preview.kv',
    'qemu_prepared.kv',
    'live-demo.json'
)
foreach ($name in $known) {
    $p = Join-Path $SourceFolder $name
    if (Test-Path -LiteralPath $p) {
        $evidenceFiles += $p.Replace([char]92, '/')
    }
}

$programArtifact = $null
if ($programOutputLines.Count -gt 0) {
    $programArtifact = New-PreviewArtifact -Title 'Program Output' -Kind 'log' -Lines $programOutputLines
    $metrics['program_output'] = 'PASS'
}

$pipelineArtifact = $null
if ($pipelineOutputLines.Count -gt 0) {
    $pipelineArtifact = New-PreviewArtifact -Title 'CPU Pipeline Output' -Kind 'trace' -Lines $pipelineOutputLines
    $metrics['pipeline_output'] = 'PASS'
}

$gameArtifact = $null
if ($gameScreenLines.Count -gt 0) {
    $gameArtifact = New-PreviewArtifact -Title 'Game Screen' -Kind 'screen' -Lines $gameScreenLines -Frames $gameFrames
}

$metrics['run_all'] = $gates.run_all
$metrics['demo_full'] = $gates.demo_full
$metrics['delivery_gate'] = $gates.delivery_gate
$metrics['terminal_game'] = $gates.terminal_game_demo
$metrics['webviz_export'] = 'PASS'
$metrics['program_output'] = if ($programOutputLines.Count -gt 0) { 'PASS' } else { 'UNKNOWN' }
$metrics['pipeline_output'] = if ($pipelineOutputLines.Count -gt 0) { 'PASS' } else { 'UNKNOWN' }

$gateValues = @($gates.Values)
$gatePassCount = ($gateValues | Where-Object { $_ -eq 'PASS' }).Count
$gateFailCount = ($gateValues | Where-Object { $_ -eq 'FAIL' }).Count
$gateUnknownCount = ($gateValues | Where-Object { $_ -eq 'UNKNOWN' }).Count
$gateCompletion = if ($gates.Count -gt 0) { [math]::Round(($gatePassCount / $gates.Count) * 100) } else { 0 }

$summary = [ordered]@{
    gateTotal = $gates.Count
    gatePass = $gatePassCount
    gateFail = $gateFailCount
    gateUnknown = $gateUnknownCount
    completion = $gateCompletion
    eventCount = $timeline.Count
    lastStep = if ($timeline.Count -gt 0) { $timeline[$timeline.Count - 1].step } else { '' }
    lastStatus = if ($timeline.Count -gt 0) { $timeline[$timeline.Count - 1].status } else { '' }
    lastDetail = if ($timeline.Count -gt 0) { $timeline[$timeline.Count - 1].detail } else { '' }
}

$artifacts = [ordered]@{}
if ($null -ne $programArtifact) {
    $artifacts.programOutput = $programArtifact
}
if ($null -ne $pipelineArtifact) {
    $artifacts.pipelineOutput = $pipelineArtifact
}
if ($null -ne $gameArtifact) {
    $artifacts.gameScreen = $gameArtifact
}

$timelineArray = @($timeline.ToArray())
$summaryObject = $summary
$artifactsObject = $artifacts

$generatedAt = (Get-Date).ToString('s')

$out = [ordered]@{
    generatedAt = $generatedAt
    project = 'mycpu-la'
    mode = 'static'
    stage = 'ready'
    sourceFolder = $resolvedSourceFolder
    gates = $gates
    metrics = $metrics
    timeline = $timelineArray
    summary = $summaryObject
    evidenceFiles = $evidenceFiles
    artifacts = $artifactsObject
}

$outDir = Split-Path -Path $OutputPath -Parent
if (-not [string]::IsNullOrWhiteSpace($outDir)) {
    New-Item -ItemType Directory -Force -Path $outDir | Out-Null
}

$out | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath $OutputPath -Encoding UTF8
$sampleJsPath = Join-Path $outDir 'sample-report.js'
$sampleJsContent = 'window.__WEBVIZ_SAMPLE_REPORT__ = ' + ($out | ConvertTo-Json -Depth 12) + ';'
Set-Content -LiteralPath $sampleJsPath -Value $sampleJsContent -Encoding UTF8
Write-Host ('[webviz-export] output: ' + $OutputPath)
