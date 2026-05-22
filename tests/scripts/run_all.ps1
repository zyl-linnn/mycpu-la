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
		'.\\build\\Debug\\mycpu_la.exe',
		'.\\build\\Release\\mycpu_la.exe',
		'.\\build\\mycpu_la.exe'
	)

	foreach ($p in $candidates) {
		if (Test-Path $p) {
			return $p
		}
	}

	throw 'mycpu_la executable not found under build output paths'
}

function Test-GdbStubHandshake {
	param(
		[string]$ExePath,
		[int]$Port = 9010
	)

	$proc = Start-Process -FilePath $ExePath -ArgumentList "--gdb-port=$Port", '--max-cycles=100000000' -PassThru
	$client = $null
	try {
		for ($i = 0; $i -lt 5000; ++$i) {
			try {
				$client = New-Object System.Net.Sockets.TcpClient
				$client.Connect('127.0.0.1', $Port)
				if ($client.Connected) {
					break
				}
			} catch {
				if ($null -ne $client) {
					$client.Dispose()
					$client = $null
				}
			}
		}

		if ($null -eq $client -or -not $client.Connected) {
			throw "gdb connect failed on 127.0.0.1:$Port"
		}

		$stream = $client.GetStream()

		function Send-GdbPacket {
			param([string]$payload)
			$sum = 0
			foreach ($c in [System.Text.Encoding]::ASCII.GetBytes($payload)) {
				$sum = ($sum + $c) -band 0xFF
			}
			$packet = '$' + $payload + '#' + ('{0:x2}' -f $sum)
			$bytes = [System.Text.Encoding]::ASCII.GetBytes($packet)
			$stream.Write($bytes, 0, $bytes.Length)
			$stream.Flush()
		}

		function Read-GdbPacket {
			param([switch]$NoAck)
			$stream.ReadTimeout = 3000
			$b = $stream.ReadByte()
			if ($b -eq 43) {
				$b = $stream.ReadByte()
			}
			while ($b -ne 36) {
				$b = $stream.ReadByte()
				if ($b -lt 0) {
					throw 'gdb packet start not found'
				}
			}
			$sb = New-Object System.Text.StringBuilder
			while (($b = $stream.ReadByte()) -ge 0) {
				if ($b -eq 35) {
					break
				}
				[void]$sb.Append([char]$b)
			}
			[void]$stream.ReadByte()
			[void]$stream.ReadByte()
			if (-not $NoAck) {
				$stream.WriteByte(43)
				$stream.Flush()
			}
			return $sb.ToString()
		}

		$attempts = 0
		while ($attempts -lt 3) {
			try {
				Send-GdbPacket 'qSupported'
				$resp = Read-GdbPacket
				if ($resp -notmatch 'PacketSize=4000') {
					throw "gdb qSupported response unexpected: $resp"
				}

				Send-GdbPacket 'QStartNoAckMode'
				$resp = Read-GdbPacket -NoAck
				if ($resp -like 'PacketSize=*') {
					$resp = Read-GdbPacket -NoAck
				}
				if ($resp -ne 'OK') {
					throw "gdb QStartNoAckMode failed: $resp"
				}

				Send-GdbPacket 'P1=8877665544332211'
				$resp = Read-GdbPacket -NoAck
				if ($resp -ne 'OK') {
					throw "gdb P write failed: $resp"
				}

				Send-GdbPacket 'p1'
				$resp = Read-GdbPacket -NoAck
				if ($resp -ne '8877665544332211') {
					throw "gdb p read mismatch: $resp"
				}

				Send-GdbPacket 'M1c000000,4:11223344'
				$resp = Read-GdbPacket -NoAck
				if ($resp -ne 'OK') {
					throw "gdb M write failed: $resp"
				}

				Send-GdbPacket 'P20=0000001c00000000'
				$resp = Read-GdbPacket -NoAck
				if ($resp -ne 'OK') {
					throw "gdb PC setup failed: $resp"
				}

				Send-GdbPacket 'm1c000000,4'
				$resp = Read-GdbPacket -NoAck
				if ($resp -ne '11223344') {
					throw "gdb m read mismatch: $resp"
				}

				Send-GdbPacket 'Z0,1c000000,4'
				$resp = Read-GdbPacket -NoAck
				if ($resp -ne 'OK') {
					throw "gdb Z0 add breakpoint failed: $resp"
				}

				Send-GdbPacket 'z0,1c000000,4'
				$resp = Read-GdbPacket -NoAck
				if ($resp -ne 'OK') {
					throw "gdb z0 remove breakpoint failed: $resp"
				}

				break
			} catch {
				++$attempts
				if ($attempts -ge 3) {
					throw
				}
			}
		}
	} finally {
		if ($null -ne $client) {
			$client.Close()
		}
		if ($null -ne $proc) {
			try {
				Stop-Process -Id $proc.Id -Force
			} catch {
			}
		}
	}
}

Write-Host "[test] configure"
& $cmake -S . -B build | Out-Host
Assert-LastExitCode 'configure'

Write-Host "[test] build"
& $cmake --build build --config Debug | Out-Host
Assert-LastExitCode 'build'

$exe = Resolve-ExePath

Write-Host "[test] smoke --help"
& $exe --help | Out-Host
Assert-LastExitCode 'smoke --help'

Write-Host "[test] smoke --stats"
& $exe --max-cycles=10 --stats | Out-Host
Assert-LastExitCode 'smoke --stats'

Write-Host "[test] built-in selftest"
& $exe --selftest | Out-Host
Assert-LastExitCode 'selftest'

Write-Host "[test] gdb stub handshake smoke"
Test-GdbStubHandshake -ExePath $exe -Port 9010

Write-Host "[test] terminal game scripted demo"
& $exe --terminal-game-demo | Out-Host
Assert-LastExitCode 'terminal-game-demo'

Write-Host "[test] qemu wrapper smoke (template kv)"
& .\tests\scripts\qemu_trace_compare.ps1 -QemuTracePath .\tests\expected\quick_ref_qemu_style.kv -Mode pipeline -MaxCycles 32 -SkipBuild | Out-Host
Assert-LastExitCode 'qemu wrapper smoke (template kv)'

$realQemuLog = '.\tests\tmp\qemu_zero.log'
$realQemuElf = '.\tests\tmp\sample_qemu_guest_zero.elf'
if ((Test-Path $realQemuLog) -and (Test-Path $realQemuElf)) {
	Write-Host "[test] qemu wrapper smoke (real qemu cpu dump)"
	& .\tests\scripts\qemu_trace_compare.ps1 -QemuTracePath $realQemuLog -ElfPath $realQemuElf -QemuStartPc 0x1d000000 -Mode pipeline -MaxCycles 8 -SkipBuild | Out-Host
	Assert-LastExitCode 'qemu wrapper smoke (real qemu cpu dump)'
} else {
	Write-Host "[test] skip real qemu smoke (missing tests/tmp/qemu_zero.log or tests/tmp/sample_qemu_guest_zero.elf)"
}

Write-Host "[test] webviz report export smoke"
& .\tests\scripts\export_webviz_report.ps1 -SourceFolder .\tests\tmp -OutputPath .\webviz\sample-report.json | Out-Host
Assert-LastExitCode 'webviz report export'

Write-Host "[test] done"
