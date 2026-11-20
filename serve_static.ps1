# ==============================================================================
# Unified Engineering Workbench - Native Windows Lightweight Static Server
# Uses built-in .NET HttpListener (no Node.js, Python, or external tools needed)
# ==============================================================================
param(
    [string]$DistPath = "dist",
    [int]$Port = 5173
)

$prefix = "http://127.0.0.1:$Port/"
$listener = New-Object System.Net.HttpListener
$listener.Prefixes.Add($prefix)

try {
    $listener.Start()
    $PID | Set-Content -Path (Join-Path $PSScriptRoot "frontend.pid") -Force
    Write-Host "[Frontend Server] Serving production assets from '$DistPath' at $prefix" -ForegroundColor Green
} catch {
    Write-Host "[Frontend Server] Error: Unable to bind $prefix - $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}

$mimeTypes = @{
    ".html" = "text/html; charset=utf-8"
    ".js"   = "application/javascript; charset=utf-8"
    ".mjs"  = "application/javascript; charset=utf-8"
    ".css"  = "text/css; charset=utf-8"
    ".json" = "application/json; charset=utf-8"
    ".svg"  = "image/svg+xml"
    ".png"  = "image/png"
    ".ico"  = "image/x-icon"
    ".stl"  = "text/plain"
    ".csv"  = "text/csv; charset=utf-8"
}

try {
    while ($listener.IsListening) {
        $context = $listener.GetContext()
        $request = $context.Request
        $response = $context.Response

        $relPath = $request.Url.LocalPath.TrimStart('/')
        if ([string]::IsNullOrEmpty($relPath) -or $relPath -eq "/") {
            $relPath = "index.html"
        }
        $relPath = $relPath.Replace('/', '\')

        # Prevent path traversal
        if ($relPath.Contains("..")) {
            $response.StatusCode = 403
            $response.Close()
            continue
        }

        # Do NOT serve index.html for API routes directed at the static server
        if ($request.Url.LocalPath.StartsWith("/api", [System.StringComparison]::OrdinalIgnoreCase) -or $relPath -like "api\*" -or $relPath -like "api/*" -or $relPath -eq "api") {
            $errBody = [System.Text.Encoding]::UTF8.GetBytes('{"status":"error","error":"API route not found on static UI server. Native C++ backend is running on http://127.0.0.1:8080/api"}')
            $response.StatusCode = 404
            $response.ContentType = "application/json; charset=utf-8"
            $response.ContentLength64 = $errBody.Length
            $response.Headers.Add("Access-Control-Allow-Origin", "*")
            $response.OutputStream.Write($errBody, 0, $errBody.Length)
            $response.Close()
            continue
        }

        $fullPath = Join-Path $DistPath $relPath

        # SPA Routing: Fall back to index.html for virtual routes
        if (-not (Test-Path -Path $fullPath -PathType Leaf)) {
            $fullPath = Join-Path $DistPath "index.html"
        }

        if (Test-Path -Path $fullPath -PathType Leaf) {
            $bytes = [System.IO.File]::ReadAllBytes($fullPath)
            $ext = [System.IO.Path]::GetExtension($fullPath).ToLower()
            $mime = if ($mimeTypes.ContainsKey($ext)) { $mimeTypes[$ext] } else { "application/octet-stream" }

            $response.ContentType = $mime
            $response.ContentLength64 = $bytes.Length
            $response.Headers.Add("Access-Control-Allow-Origin", "*")
            $response.StatusCode = 200
            $response.OutputStream.Write($bytes, 0, $bytes.Length)
        } else {
            $response.StatusCode = 404
        }

        $response.Close()
    }
} finally {
    if ($listener.IsListening) {
        $listener.Stop()
    }
}
