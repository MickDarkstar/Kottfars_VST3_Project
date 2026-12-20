param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("Major", "Minor", "Patch")]
    [string]$Part
)

$ErrorActionPreference = "Stop"
$utf8NoBom = [System.Text.UTF8Encoding]::new($false)

# Works whether placed in project root or a scripts/ subfolder
$projectRoot = if (Test-Path (Join-Path $PSScriptRoot "CMakeLists.txt")) {
    $PSScriptRoot
} else {
    Split-Path -Parent $PSScriptRoot
}

$cmakeListsPath = Join-Path $projectRoot "CMakeLists.txt"
if (-not (Test-Path $cmakeListsPath)) {
    throw "Could not find CMakeLists.txt at $cmakeListsPath"
}

$content = [System.IO.File]::ReadAllText($cmakeListsPath)

$projectPattern = '(?m)^project\(Kottfars VERSION (\d+)\.(\d+)\.(\d+)\)\s*$'
$projectMatches = [regex]::Matches($content, $projectPattern)
if ($projectMatches.Count -ne 1) {
    throw "Expected exactly one Kottfars project version in $cmakeListsPath."
}

$major = [long]::Parse($projectMatches[0].Groups[1].Value)
$minor = [long]::Parse($projectMatches[0].Groups[2].Value)
$patch = [long]::Parse($projectMatches[0].Groups[3].Value)
$currentVersion = "$major.$minor.$patch"

switch ($Part) {
    "Major" { $major++; $minor = 0; $patch = 0 }
    "Minor" { $minor++; $patch = 0 }
    "Patch" { $patch++ }
}

$nextVersion = "$major.$minor.$patch"
$escapedCurrent = [regex]::Escape($currentVersion)

$juceVersionPattern = '(?m)^\s+VERSION "' + $escapedCurrent + '"\s*$'
$productNamePattern = '(?m)^\s+PRODUCT_NAME "Kottfars ' + $escapedCurrent + '"\s*$'
$pluginCodePattern  = '(?m)^\s+PLUGIN_CODE [A-Za-z0-9]{4}\s*$'

if ([regex]::Matches($content, $juceVersionPattern).Count -ne 1) {
    throw "Expected exactly one JUCE plugin VERSION matching $currentVersion."
}
if ([regex]::Matches($content, $productNamePattern).Count -ne 1) {
    throw "Expected exactly one PRODUCT_NAME matching Kottfars $currentVersion."
}
if ([regex]::Matches($content, $pluginCodePattern).Count -ne 1) {
    throw "Expected exactly one PLUGIN_CODE in $cmakeListsPath."
}

# Unique 4-char VST3 PLUGIN_CODE so Cubase keeps old and new versions side-by-side
$chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
$c3 = $chars[($major * 10 + $minor) % 36]
$c4 = $chars[$patch % 36]
$nextPluginCode = "Kt$c3$c4"

$content = [regex]::Replace($content, $projectPattern, "project(Kottfars VERSION $nextVersion)", 1)
$content = [regex]::Replace($content, $juceVersionPattern, "    VERSION `"$nextVersion`"", 1)
$content = [regex]::Replace($content, $productNamePattern, "    PRODUCT_NAME `"Kottfars $nextVersion`"", 1)
$content = [regex]::Replace($content, $pluginCodePattern, "    PLUGIN_CODE $nextPluginCode", 1)
[System.IO.File]::WriteAllText($cmakeListsPath, $content, $utf8NoBom)

# Update PluginProcessor.h getName() if versioned
$procHeaderPath = Join-Path $projectRoot "Source\PluginProcessor.h"
if (Test-Path $procHeaderPath) {
    $procHeader = [System.IO.File]::ReadAllText($procHeaderPath)
    $procUpdated = $procHeader -replace 'K\\xc3\\xb6ttf\\xc3\\xa4rs[^"]*', "K\xc3\xb6ttf\xc3\xa4rs $nextVersion"
    [System.IO.File]::WriteAllText($procHeaderPath, $procUpdated, $utf8NoBom)
}

# Update PluginEditor.cpp fallback version string
$editorCppPath = Join-Path $projectRoot "Source\PluginEditor.cpp"
if (Test-Path $editorCppPath) {
    $editorCpp = [System.IO.File]::ReadAllText($editorCppPath)
    $editorUpdated = $editorCpp -replace '#define JucePlugin_VersionString "\d+\.\d+\.\d+"', "#define JucePlugin_VersionString `"$nextVersion`""
    [System.IO.File]::WriteAllText($editorCppPath, $editorUpdated, $utf8NoBom)
}

Write-Host "Version bumped from $currentVersion to $nextVersion ($Part) [PLUGIN_CODE: $nextPluginCode]." -ForegroundColor Green
Write-Host "Run CMake reconfigure & build when ready:" -ForegroundColor Yellow
Write-Host '  cmake -S . -B build -G "Visual Studio 17 2022" -A x64'
Write-Host '  cmake --build build --config Release --target Kottfars_VST3 Kottfars_Standalone'