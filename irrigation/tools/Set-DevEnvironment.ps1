# Dot-source from PowerShell: . ./tools/Set-DevEnvironment.ps1
$config = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'project-paths.json') -Raw | ConvertFrom-Json
if (!$env:VERSOVAHTI_TOOLS_ROOT) { $env:VERSOVAHTI_TOOLS_ROOT = $config.toolsRoot }
if (!$env:VERSOVAHTI_BUILD_ROOT) { $env:VERSOVAHTI_BUILD_ROOT = $config.buildRoot }
$devToolsRoot = $env:VERSOVAHTI_TOOLS_ROOT
$jdk = Get-ChildItem -LiteralPath (Join-Path $devToolsRoot 'jdk') -Directory -Filter 'jdk-17*' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($jdk) { $env:JAVA_HOME = $jdk.FullName }
$env:ANDROID_HOME = Join-Path $devToolsRoot 'android-sdk'
$env:ANDROID_USER_HOME = Join-Path $devToolsRoot 'android-user'
$env:GRADLE_USER_HOME = Join-Path $devToolsRoot 'gradle-home'
$env:CJSON_DIR = Join-Path $devToolsRoot 'cjson-1.7.19'
if (!$env:ZIG -and !$env:CXX) { $env:ZIG = Join-Path $devToolsRoot 'zig-x86_64-windows-0.15.2/zig.exe' }
$env:Path = "$(Join-Path $devToolsRoot 'gradle-9.6.0/bin');$env:JAVA_HOME/bin;$env:Path"
