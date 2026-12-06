<#
.SYNOPSIS
    Generates ui-schema.json from ui-schema.template.h by extracting
    #define NAME VALUE pairs from alarm-core-public-defs.h and
    alarm-core-internal-defs.h, then substituting matching bare tokens
    in the JSON template with their literal values.
#>

$ErrorActionPreference = "Stop"

$repoRoot    = Split-Path -Parent $PSScriptRoot
$dataDir     = Join-Path $repoRoot "alarm_core_arduino\data"
$template    = Join-Path $dataDir "ui-schema.template.h"
$finalOutput = Join-Path $dataDir "ui-schema.json"

$publicDefs   = Join-Path $repoRoot "alarm-core-public-defs.h"
$internalDefs = Join-Path $repoRoot "src\alarm-core-internal-defs.h"

foreach ($f in @($template, $publicDefs, $internalDefs)) {
    if (-not (Test-Path $f)) { throw "Required file not found: $f" }
}

function Get-Defines([string]$path) {
    $defines = @{}
    # Matches: #define NAME "value"   or   #define NAME 123   (single-line only)
    $pattern = '^\s*#define\s+(\w+)\s+(.+?)\s*(//.*)?$'
    Get-Content -Path $path | ForEach-Object {
        if ($_ -match $pattern) {
            $name  = $Matches[1]
            $value = $Matches[2].Trim()
            # Skip function-like macros, e.g. NAME(x)
            if ($name -notmatch '\($') {
                $defines[$name] = $value
            }
        }
    }
    return $defines
}

$allDefines = @{}
(Get-Defines $publicDefs).GetEnumerator()   | ForEach-Object { $allDefines[$_.Key] = $_.Value }
(Get-Defines $internalDefs).GetEnumerator() | ForEach-Object { $allDefines[$_.Key] = $_.Value }

Write-Host "Extracted $($allDefines.Count) defines from headers."

# Read the template, strip the #include lines (not needed anymore), then
# substitute each known macro token (whole-word match) with its value.
$templateLines = Get-Content -Path $template | Where-Object { $_ -notmatch '^\s*#include\b' }
$templateText  = $templateLines -join "`n"

foreach ($name in $allDefines.Keys) {
    $value = $allDefines[$name]
    # Whole-word replace to avoid partial matches (e.g. ZN_NAME_KEY_STR vs ZN_NAME_KEY_STR_X)
    $templateText = [regex]::Replace($templateText, "\b$name\b", { param($m) $value })
}

# Validate result is parseable JSON
try {
    $parsed = $templateText | ConvertFrom-Json -ErrorAction Stop
    $pretty = $parsed | ConvertTo-Json -Depth 20
    Set-Content -Path $finalOutput -Value $pretty -Encoding UTF8
    Write-Host "Generated: $finalOutput"
}
catch {
    $rawOutput = Join-Path $dataDir "ui-schema.raw.json"
    Set-Content -Path $rawOutput -Value $templateText -Encoding UTF8
    Write-Error "Substituted output is not valid JSON. Raw output retained at: $rawOutput"
    throw
}