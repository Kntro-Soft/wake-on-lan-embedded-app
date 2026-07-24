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
    if ($Upload -and $Monitor) { pio run --target upload --target monitor }
    elseif ($Upload)           { pio run --target upload }
    else                       { pio run }
} finally {
    Pop-Location
}
