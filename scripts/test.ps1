param(
    [string]$Preset = "windows-debug"
)
$ErrorActionPreference = "Stop"
ctest --preset $Preset --output-on-failure
