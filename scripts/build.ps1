<#
.SYNOPSIS
  Loads the .env and builds (optionally uploads) the firmware with PlatformIO.
.EXAMPLE
  ./scripts/build.ps1            # build only
  ./scripts/build.ps1 -Upload    # build and upload to the ESP32
  ./scripts/build.ps1 -Upload -Monitor   # upload and open the serial monitor
#>
param(
    [switch]$Upload,
    [switch]$Monitor
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$envFile = Join-Path $root ".env"

if (-not (Test-Path $envFile)) {
    Write-Error "No .env found. Copy .env.example to .env and fill in your values."
}

# PlatformIO Core is not always on PATH: the VS Code extension installs it under
# ~/.platformio/penv without exporting it. Resolve the executable before building.
function Resolve-Pio {
    $onPath = Get-Command pio -ErrorAction SilentlyContinue
    if ($onPath) { return $onPath.Source }

    $fallback = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\platformio.exe"
    if (Test-Path $fallback) { return $fallback }

    Write-Error ("PlatformIO Core not found. Install it from " +
                 "https://docs.platformio.org/en/latest/core/installation/ " +
                 "or add 'pio' to your PATH.")
}

$pio = Resolve-Pio

# Load the .env variables into the process environment.
Get-Content $envFile | ForEach-Object {
    $line = $_.Trim()
    if ($line -and -not $line.StartsWith("#") -and $line.Contains("=")) {
        $key, $value = $line.Split("=", 2)
        [Environment]::SetEnvironmentVariable($key.Trim(), $value.Trim(), "Process")
    }
}

Push-Location $root
try {
    if ($Upload -and $Monitor) { & $pio run --target upload --target monitor }
    elseif ($Upload)           { & $pio run --target upload }
    else                       { & $pio run }
} finally {
    Pop-Location
}
