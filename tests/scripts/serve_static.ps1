param(
    [string]$RootPath = (Join-Path $PSScriptRoot '..\..'),
    [int]$Port = 8123
)

$ErrorActionPreference = 'Stop'

$root = [System.IO.Path]::GetFullPath($RootPath)
if (-not (Test-Path -LiteralPath $root)) {
    throw "Root path not found: $root"
}

$listener = [System.Net.HttpListener]::new()
$prefix = "http://127.0.0.1:$Port/"
$listener.Prefixes.Add($prefix)
$listener.Start()

function Get-ContentType([string]$path) {
    switch ([System.IO.Path]::GetExtension($path).ToLowerInvariant()) {
        '.html' { 'text/html; charset=utf-8' }
        '.js' { 'application/javascript; charset=utf-8' }
        '.css' { 'text/css; charset=utf-8' }
        '.json' { 'application/json; charset=utf-8' }
        '.txt' { 'text/plain; charset=utf-8' }
        default { 'application/octet-stream' }
    }
}

function Resolve-RequestPath([string]$urlPath) {
    $path = [System.Uri]::UnescapeDataString($urlPath.TrimStart('/'))
    if ([string]::IsNullOrWhiteSpace($path)) {
        $path = 'webviz/index.html'
    }
    $full = [System.IO.Path]::GetFullPath((Join-Path $root $path))
    if (-not $full.StartsWith($root, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw 'path traversal blocked'
    }
    if (Test-Path -LiteralPath $full -PathType Container) {
        $full = Join-Path $full 'index.html'
    }
    return $full
}

Write-Host "[serve-static] root=$root"
Write-Host "[serve-static] url=$prefix"

try {
    while ($listener.IsListening) {
        $context = $listener.GetContext()
        try {
            $requestPath = Resolve-RequestPath $context.Request.Url.AbsolutePath
            if (-not (Test-Path -LiteralPath $requestPath)) {
                $context.Response.StatusCode = 404
                $bytes = [System.Text.Encoding]::UTF8.GetBytes('404 not found')
                $context.Response.ContentType = 'text/plain; charset=utf-8'
                $context.Response.OutputStream.Write($bytes, 0, $bytes.Length)
                continue
            }

            $bytes = [System.IO.File]::ReadAllBytes($requestPath)
            $context.Response.StatusCode = 200
            $context.Response.ContentType = Get-ContentType $requestPath
            $context.Response.ContentLength64 = $bytes.Length
            $context.Response.OutputStream.Write($bytes, 0, $bytes.Length)
        } catch {
            $context.Response.StatusCode = 500
            $bytes = [System.Text.Encoding]::UTF8.GetBytes($_.Exception.Message)
            $context.Response.ContentType = 'text/plain; charset=utf-8'
            $context.Response.OutputStream.Write($bytes, 0, $bytes.Length)
        } finally {
            $context.Response.OutputStream.Close()
        }
    }
} finally {
    $listener.Stop()
    $listener.Close()
}