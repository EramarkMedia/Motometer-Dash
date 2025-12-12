$ErrorActionPreference = 'Stop'

$port = 8000
$root = (Get-Location).Path

function Get-ContentType([string]$path) {
  switch ([IO.Path]::GetExtension($path).ToLowerInvariant()) {
    '.html' { 'text/html; charset=utf-8' }
    '.htm'  { 'text/html; charset=utf-8' }
    '.js'   { 'text/javascript; charset=utf-8' }
    '.css'  { 'text/css; charset=utf-8' }
    '.svg'  { 'image/svg+xml; charset=utf-8' }
    '.json' { 'application/json; charset=utf-8' }
    '.png'  { 'image/png' }
    '.jpg'  { 'image/jpeg' }
    '.jpeg' { 'image/jpeg' }
    '.gif'  { 'image/gif' }
    '.ico'  { 'image/x-icon' }
    '.txt'  { 'text/plain; charset=utf-8' }
    default { 'application/octet-stream' }
  }
}

$listener = New-Object System.Net.HttpListener
$listener.Prefixes.Add("http://localhost:$port/")

Write-Host "Starting PowerShell web server..." -ForegroundColor Cyan
Write-Host "Root: $root" -ForegroundColor Gray
Write-Host "Open: http://localhost:$port/motometer_dash.html" -ForegroundColor Green
Write-Host "Press Ctrl+C to stop." -ForegroundColor Gray

$listener.Start()

try {
  while ($listener.IsListening) {
    $context = $listener.GetContext()
    $request = $context.Request
    $response = $context.Response

    try {
      $path = [Uri]::UnescapeDataString($request.Url.AbsolutePath)
      if ([string]::IsNullOrWhiteSpace($path) -or $path -eq '/') {
        $path = '/motometer_dash.html'
      }

      # Prevent path traversal
      $relative = $path.TrimStart('/') -replace '/', [IO.Path]::DirectorySeparatorChar
      $fullPath = [IO.Path]::GetFullPath((Join-Path $root $relative))
      if (-not $fullPath.StartsWith($root, [System.StringComparison]::OrdinalIgnoreCase)) {
        $response.StatusCode = 403
        $bytes = [Text.Encoding]::UTF8.GetBytes('403 Forbidden')
        $response.OutputStream.Write($bytes, 0, $bytes.Length)
        continue
      }

      if (-not (Test-Path -LiteralPath $fullPath -PathType Leaf)) {
        $response.StatusCode = 404
        $bytes = [Text.Encoding]::UTF8.GetBytes('404 Not Found')
        $response.OutputStream.Write($bytes, 0, $bytes.Length)
        continue
      }

      $contentType = Get-ContentType $fullPath
      $response.ContentType = $contentType

      # Basic caching off (helps iterative edits)
      $response.Headers['Cache-Control'] = 'no-store'

      $bytes = [IO.File]::ReadAllBytes($fullPath)
      $response.ContentLength64 = $bytes.Length
      $response.OutputStream.Write($bytes, 0, $bytes.Length)
    } catch {
      $response.StatusCode = 500
      $bytes = [Text.Encoding]::UTF8.GetBytes("500 Server Error\n$($_.Exception.Message)")
      $response.OutputStream.Write($bytes, 0, $bytes.Length)
    } finally {
      $response.OutputStream.Close()
    }
  }
} finally {
  $listener.Stop()
  $listener.Close()
}
