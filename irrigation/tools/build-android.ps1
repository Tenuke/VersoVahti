param([switch]$Offline, [switch]$Lint)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Set-DevEnvironment.ps1')
$gradle = Join-Path $env:VERSOVAHTI_TOOLS_ROOT 'gradle-9.6.0/bin/gradle.bat'
$cache = Join-Path $env:VERSOVAHTI_BUILD_ROOT 'android/project-cache'
$arguments = @('-p', (Join-Path $PSScriptRoot '../android'), '--project-cache-dir', $cache, ':app:assembleDebug')
if ($Offline) { $arguments += '--offline' }
if ($Lint) { $arguments += @(':app:lintDebug', ':app:lintRelease') }
& $gradle @arguments
if ($LASTEXITCODE -ne 0) { throw "Android build failed: $LASTEXITCODE" }
